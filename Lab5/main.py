from Pyro4 import expose


class Solver:
    def __init__(self, workers=None, input_file_name=None, output_file_name=None):
        self.input_file_name = input_file_name
        self.output_file_name = output_file_name
        self.workers = workers
        print("Inited")

    def solve(self):
        print("Job Started")
        # Read n and matrices A, B from input file
        A, B = self.read_input()
        n = len(A)

        # Level 1: Master prepares the 7 sub-problems for P1-P7
        tasks = self.prepare_level_one(A, B)

        # Map: Distribute the 7 tasks among available workers
        # Map: Distribute the 7 tasks among available workers
        mapped = []
        num_workers = len(self.workers)

        # Calculate chunk size to distribute tasks sequentially
        chunk_size = (len(tasks) + num_workers - 1) // num_workers

        for i in range(num_workers):
            # Assign contiguous chunks of tasks to workers
            worker_tasks = tasks[i * chunk_size: (i + 1) * chunk_size]
            if worker_tasks:
                mapped.append(self.workers[i].mymap(worker_tasks))

        print('Map finished: ', len(mapped))

        # Reduce: Master collects and combines P1-P7 into the final matrix
        reduced = self.myreduce(mapped, n)
        print("Reduce finished")

        # Output result
        self.write_output(reduced)
        print("Job Finished")

    @staticmethod
    @expose
    def mymap(worker_tasks):
        """
        Calculates assigned Strassen products using local recursion.
        """
        results = []
        for mat_a, mat_b in worker_tasks:
            # Worker performs full recursion locally
            results.append(Solver.strassen_recursive(mat_a, mat_b))
        return results

    @staticmethod
    def strassen_recursive(A, B):
        n = len(A)
        # Base case: as small as possible
        if n == 1:
            return [[A[0][0] * B[0][0]]]

        # Split and recurse
        A11, A12, A21, A22 = Solver.split(A)
        B11, B12, B21, B22 = Solver.split(B)

        P1 = Solver.strassen_recursive(A11, Solver.sub(B12, B22))
        P2 = Solver.strassen_recursive(Solver.add(A11, A12), B22)
        P3 = Solver.strassen_recursive(Solver.add(A21, A22), B11)
        P4 = Solver.strassen_recursive(A22, Solver.sub(B21, B11))
        P5 = Solver.strassen_recursive(Solver.add(A11, A22), Solver.add(B11, B22))
        P6 = Solver.strassen_recursive(Solver.sub(A12, A22), Solver.add(B21, B22))
        P7 = Solver.strassen_recursive(Solver.sub(A11, A21), Solver.add(B11, B12))

        return Solver.assemble(P1, P2, P3, P4, P5, P6, P7, n)

    @staticmethod
    @expose
    def myreduce(mapped, n):
        """
        Assembles the final Level 1 quadrants.
        """
        all_ps = []
        for x in mapped:
            # Handle Pyro4 result wrapping
            res_list = x.value if hasattr(x, 'value') else x
            all_ps.extend(res_list)

        return Solver.assemble(all_ps[0], all_ps[1], all_ps[2], all_ps[3],
                               all_ps[4], all_ps[5], all_ps[6], n)

    # --- Matrix Utility Methods ---
    @staticmethod
    def split(M):
        mid = len(M) // 2
        return ([r[:mid] for r in M[:mid]], [r[mid:] for r in M[:mid]],
                [r[:mid] for r in M[mid:]], [r[mid:] for r in M[mid:]])

    @staticmethod
    def add(A, B):
        return [[A[i][j] + B[i][j] for j in range(len(A))] for i in range(len(A))]

    @staticmethod
    def sub(A, B):
        return [[A[i][j] - B[i][j] for j in range(len(A))] for i in range(len(A))]

    @staticmethod
    def assemble(P1, P2, P3, P4, P5, P6, P7, n):
        mid = n // 2
        C = [[0] * n for _ in range(n)]
        for i in range(mid):
            for j in range(mid):
                C[i][j] = P5[i][j] + P4[i][j] - P2[i][j] + P6[i][j]
                C[i][j + mid] = P1[i][j] + P2[i][j]
                C[i + mid][j] = P3[i][j] + P4[i][j]
                C[i + mid][j + mid] = P5[i][j] + P1[i][j] - P3[i][j] - P7[i][j]
        return C

    def prepare_level_one(self, A, B):
        A11, A12, A21, A22 = self.split(A)
        B11, B12, B21, B22 = self.split(B)
        return [
            (A11, self.sub(B12, B22)), (self.add(A11, A12), B22),
            (self.add(A21, A22), B11), (A22, self.sub(B21, B11)),
            (self.add(A11, A22), self.add(B11, B22)),
            (self.sub(A12, A22), self.add(B21, B22)),
            (self.sub(A11, A21), self.add(B11, B12))
        ]

    def read_input(self):
        f = open(self.input_file_name, 'r')
        # Assuming format: n on line 1, then matrix rows
        lines = f.readlines()
        f.close()
        n = int(lines[0].strip())
        matrix_data = [list(map(int, l.split())) for l in lines[1:]]
        A = matrix_data[:n]
        B = matrix_data[n:]
        return A, B

    def write_output(self, output):
        f = open(self.output_file_name, 'w')
        for row in output:
            f.write(" ".join(map(str, row)) + "\n")
        f.close()