#include <iostream>
#include <vector>   
#include <fstream>  
#include <omp.h>   

bool isPrime(int n) {
    if (n <= 1) return false;
    for (int i = 2; i < n; i++) {
        if (n % i == 0) {
            return false;
        }
    }
    return true;
}

int SerialPrimeCount(int maxRange, std::vector<int>& foundPrimes) {
    int count = 0;

    if (maxRange >= 2) {
        foundPrimes.push_back(2);
        count++;
    }

    for (int i = 3; i <= maxRange; i += 2) {
        if (isPrime(i)) {
            foundPrimes.push_back(i);
            count++;
        }
    }
    return count;
}

int main() {
    setvbuf(stdout, NULL, _IONBF, 0);

    int maxRange = 0;
    int numThreads = 0;
    int totalPrimes = 0;
    int serialPrimes = 0;
    double Start, Finish, Duration;

    printf("OpenMP Prime Number Search Program\n");

    do {
        printf("\nEnter the maximum range (e.g., 100000): ");
        scanf_s("%d", &maxRange);
        if (maxRange < 2) {
            printf("Range must be >= 2!\n");
        }
    } while (maxRange < 2);

    do {
        printf("Enter the number of threads to use: ");
        scanf_s("%d", &numThreads);
        if (numThreads < 1) {
            printf("Number of threads must be >= 1!\n");
        }
    } while (numThreads < 1);

    omp_set_num_threads(numThreads);

    // кожен потік матиме свій окремий вектор для збереження чисел, щоб вони не заважали один одному
    std::vector<std::vector<int>> threadPrimes(numThreads);

    // 1. OpenMP
    Start = omp_get_wtime();

    // директива OpenMP. reduction(+:totalPrimes) автоматично додає локальні суми до загальної
#pragma omp parallel reduction(+:totalPrimes)
    {
        int thread_id = omp_get_thread_num();     
        int actual_threads = omp_get_num_threads(); 
        int localCount = 0;

        // потік 0 завжди перевіряє двійку
        if (thread_id == 0 && maxRange >= 2) {
            threadPrimes[thread_id].push_back(2);
            localCount++;
        }

        // циклічний розподіл лише непарних чисел
        for (int i = 3 + (thread_id * 2); i <= maxRange; i += (actual_threads * 2)) {
            if (isPrime(i)) {
                threadPrimes[thread_id].push_back(i);
                localCount++;
            }
        }
        totalPrimes += localCount; // додаємо до загальної суми
    }

    // запис у файл
    std::ofstream outFile("results_parallel_omp.txt", std::ios::out);
    if (outFile.is_open()) {
        for (int i = 0; i < numThreads; i++) {
            outFile << "Thread " << i << ": ";
            for (int prime : threadPrimes[i]) {
                outFile << prime << " ";
            }
            outFile << "\n";
        }
        outFile.close();
    }

    Finish = omp_get_wtime();
    Duration = Finish - Start;

    // 2. Послідовний алгоритм і порівняння
    printf("\nParallel Execution Time: %f seconds\n", Duration);
    printf("Total primes found (Parallel): %d\n", totalPrimes);

    printf("\nRunning Serial Algorithm for comparison...\n");

    std::vector<int> serialPrimesList;
    double serialStart = omp_get_wtime();

    serialPrimes = SerialPrimeCount(maxRange, serialPrimesList);

    std::ofstream serialFile("results_serial.txt", std::ios::out);
    if (serialFile.is_open()) {
        serialFile << "Serial Algorithm Results:\n";
        for (int prime : serialPrimesList) {
            serialFile << prime << " ";
        }
        serialFile << "\n";
        serialFile.close();
    }

    double serialFinish = omp_get_wtime();
    double serialDuration = serialFinish - serialStart;

    printf("Serial Execution Time: %f seconds\n", serialDuration);
    printf("Total primes found (Serial): %d\n", serialPrimes);

    if (totalPrimes == serialPrimes) {
        printf("\nThe results are identical.\n");
        printf("Speedup: %f\n", serialDuration / Duration);
    }
    else {
        printf("\nERROR: Results are NOT identical.\n");
    }

    return 0;
}