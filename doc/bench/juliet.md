# Juliet C/C++ 1.3: recall per CWE

Measured with `tools/run_juliet.sh WORK_DIR 100` on 2026-12-13: an even sample of 100 test cases per CWE
(all of CWE-562, 96 Linux cases of CWE-775), Oculus main with LLVM 20.1.2. A test case is found when a mapped rule
reports in its files with `-DOMITGOOD`; it has a false finding when a mapped rule reports with `-DOMITBAD`.

1499 test cases, 174 found (12 %), 60 with false findings.

| CWE | OC rules | test cases | found | recall | cases with false findings |
|---|---|---:|---:|---:|---:|
| CWE-121 | 130,203,473,474 | 100 | 1 | 1 % | 0 |
| CWE-122 | 130,203,473,474 | 100 | 1 | 1 % | 0 |
| CWE-124 | 130,203 | 100 | 19 | 19 % | 0 |
| CWE-126 | 130,203,474 | 100 | 0 | 0 % | 0 |
| CWE-127 | 130,203 | 100 | 19 | 19 % | 0 |
| CWE-190 | 444,442 | 100 | 0 | 0 % | 0 |
| CWE-191 | 444,442 | 100 | 0 | 0 % | 0 |
| CWE-369 | 445 | 100 | 18 | 18 % | 18 |
| CWE-401 | 172 | 100 | 1 | 1 % | 1 |
| CWE-415 | 173,447 | 100 | 21 | 21 % | 20 |
| CWE-416 | 447 | 100 | 9 | 9 % | 0 |
| CWE-457 | 60 | 100 | 13 | 13 % | 0 |
| CWE-476 | 422 | 100 | 19 | 19 % | 5 |
| CWE-562 | 135 | 3 | 1 | 33 % | 0 |
| CWE-690 | 422 | 100 | 32 | 32 % | 0 |
| CWE-775 | 172 | 96 | 20 | 21 % | 16 |
