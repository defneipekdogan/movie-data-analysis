# Movie data explorer

A menu-driven C program for browsing film records. It reads semicolon-separated rows into two resizable arrays of structs. Custom comparators let qsort order the records by title, budget, year or votes. Title lookup scans the arrays for the first exact match.

## Run from this directory

```sh
cc -std=c11 -Wall -Wextra main.c -o movies
./movies
```

## Try the sample

The three films in movie.txt are fictional. Choose 6 and enter `Night Ferry` to see its 2024 release year and 310 votes. Choose 7 to count two dramas, one comedy and one mystery. Choose 8 to quit.

To try another dataset, keep the header and 12 fields in the same order. Use commas between directors or genres. The parser does not support quoted separators. Keep lines under 4096 bytes and titles unique for unambiguous results.

## Full dataset check

The coursework dataset contains 3,450 data rows. The portfolio version checks field counts before parsing. It accepted 3,449 rows and reported one row with 22 fields instead of 12. The check covers structure only. Genre counts preserve spelling variants and title search returns the first match. Budget listings use descending year, then descending budget.

The repository includes only fictional sample data. Run the seven menu operations on the sample with the following command after compiling.

```sh
printf '1\n2\n3\n4\n5\n6\nNight Ferry\n7\n8\n' | ./movies
```
