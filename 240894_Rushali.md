# CS253 Assignment : Memory-Efficient Versioned File Indexerøø
**Student:** Rushali (Roll No: 240894)

## Overview
This program is a memory-efficient versioned file indexer written in C++. It processes large text files incrementally using a fixed-size buffer, ensuring that memory usage remains independent of the file size and only grows with the number of unique words.

## Compilation Instructions
To compile the program, run the following command in your terminal:
`clang++ -std=c++11 240894_Rushali.cpp -o analyzer`


## Execution Examples
The program requires command-line arguments. The buffer size must be between 256 and 1024 KB.

**1. Word Frequency Query (Single File):**
`./analyzer --file dataset_v1.txt --version v1 --buffer 512 --query word --word error`
`./analyzer --file dataset_v2.txt --version v2 --buffer 512 --query word --word error`

**2. Top-K Query (Single File):**
`./analyzer --file dataset_v1.txt --version v1 --buffer 512 --query top --top 10`
`./analyzer --file dataset_v2.txt --version v2 --buffer 512 --query top --top 10`

**3. Difference Query (Two Files):**
`./analyzer --file1 dataset_v1.txt --version1 v1 --file2 dataset_v2.txt --version2 v2 --buffer 512 --query diff --word error`
