import hashlib
import threading
import time
import logging

logging.basicConfig(level=logging.INFO, format='[%(threadName)-10s] %(message)s')


class Wallet:
    def __init__(self, name, balances):
        self.name = name
        self.balances = balances

    def __repr__(self):
        return f"{self.name} Balances: {self.balances}"


class Participant(threading.Thread):
    def __init__(self, name, role, wallet, offer, hash_lock=None, secret=None):
        super().__init__(name=name)
        self.participant_name = name
        self.role = role
        self.wallet = wallet
        self.offer = offer  # Що віддає: {'currency': 'BTC', 'amount': 1.5}
        self.hash_lock = hash_lock
        self.secret = secret

        self.contract_deployed = threading.Event()
        self.contract_redeemed = threading.Event()
        self.revealed_secret = None

    def run(self):
        # Імітація заморозки коштів (Escrow)
        curr = self.offer['currency']
        amount = self.offer['amount']
        if self.wallet.balances.get(curr, 0) >= amount:
            self.wallet.balances[curr] -= amount
            logging.info(f"Заморожено {amount} {curr} для контракту.")
        else:
            logging.error("Недостатньо коштів!")
            return

        if self.role == 'initiator':
            self.run_initiator()
        else:
            self.run_follower()

    def run_initiator(self):
        logging.info(f"Контракт створено (Hash: {self.hash_lock[:10]}...)")
        self.contract_deployed.set()

        # Чекаємо, поки ланцюг замкнеться
        time.sleep(2)

        logging.info(f"Активуємо своп! Розкриваю секрет: {self.secret}")
        self.revealed_secret = self.secret
        self.contract_redeemed.set()

    def run_follower(self):
        self.contract_deployed.wait()
        logging.info(f"Бачу хеш. Створюю зустрічний контракт на {self.offer['amount']} {self.offer['currency']}.")
        # В реальності тут була б перевірка умов контракту від попереднього учасника

    def claim_funds(self, secret, amount, currency):
        # Додаємо отримані кошти до гаманця
        logging.info(f"Отримано {amount} {currency}!")
        self.wallet.balances[currency] = self.wallet.balances.get(currency, 0) + amount
        self.revealed_secret = secret
        self.contract_redeemed.set()

    def refund_funds(self):
        # Повернення коштів у разі невдачі
        curr = self.offer['currency']
        amount = self.offer['amount']
        self.wallet.balances[curr] += amount
        logging.warning(f"Контракт скасовано. {amount} {curr} повернуто власнику.")


def run_simulation(fail=False):
    status = "НЕВДАЛИЙ (Таймаут)" if fail else "ВДАЛИЙ"
    print(f"\n{'=' * 20} СЦЕНАРІЙ: {status} {'=' * 20}")

    # Початкові статки
    w_alice = Wallet("Alice", {"BTC": 1.0, "SOL": 0.0})
    w_bob = Wallet("Bob", {"ETH": 10.0, "BTC": 0.0})
    w_charli = Wallet("Charli", {"SOL": 100.0, "ETH": 0.0})

    secret = "top_secret_2026"
    h_lock = hashlib.sha256(secret.encode()).hexdigest()

    # Створюємо учасників з їхніми пропозиціями
    alice = Participant("Alice", "initiator", w_alice, {'currency': 'BTC', 'amount': 1.0}, h_lock, secret)
    bob = Participant("Bob", "follower", w_bob, {'currency': 'ETH', 'amount': 10.0}, h_lock)
    charli = Participant("Charli", "follower", w_charli, {'currency': 'SOL', 'amount': 100.0}, h_lock)

    participants = [alice, bob, charli]
    for p in participants: p.start()

    if not fail:
        alice.contract_redeemed.wait()
        s = alice.revealed_secret

        # Аліса забирає SOL у Чарлі
        alice.claim_funds(s, 100.0, "SOL")
        # Чарлі забирає ETH у Боба
        charli.claim_funds(s, 10.0, "ETH")
        # Боб забирає BTC у Аліси
        bob.claim_funds(s, 1.0, "BTC")
    else:
        time.sleep(2)
        for p in participants: p.refund_funds()

    for p in participants: p.join(timeout=1)

    print("\nФІНАЛЬНІ БАЛАНСИ:")
    print(w_alice)
    print(w_bob)
    print(w_charli)


if __name__ == "__main__":
    run_simulation(fail=False)
    time.sleep(1)
    run_simulation(fail=True)