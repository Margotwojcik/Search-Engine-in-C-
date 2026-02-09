

**C++ Search Engine** is an advanced text search engine written in C++. It allows users to search documents by keywords, category, and date, offering premium features such as fuzzy search, logical queries, and dynamic document addition.

---

## Features

1. **Case-insensitive search** – letter case does not matter.  
2. **Multi-word queries** – search for multiple words at once.  
3. **Fuzzy search** – tolerates typos in queries (e.g., `C+` will find `C++`).  
4. **Logical operators**: `AND`, `OR`, `NOT` – precise result filtering.  
5. **Top N results** – displays up to 5 most relevant documents.  
6. **Snippets with highlights** – shows text fragments with highlighted query words (`**C++**`).  
7. **Filtering by category and date** – narrow down results by category or date range.  
8. **Dynamic document management** – add new documents while the program is running.  
9. **Stop words removal** – ignores common words like "the", "and", "is".  
10. **Sorting** – results sorted by relevance, and by date in case of a tie.

---

## Data File Format

The engine uses a `documents.txt` file with the following format:
ID|Title|Content|Category|YYYY-MM-DD

Example:

0|C++ Basics|C++ is a fast programming language. It is widely used for system programming and game development.|programming|2024-01-10
1|Algorithms|Algorithms and data structures are fundamental in computer science and programming.|computer_science|2024-02-01
...
19|Back-end Development|Node.js, Django, and Flask are commonly used for server-side development.|web|2024-04-12

Example Usage

Query:
C++ AND memory NOT Python
Output:
Search results:
Title: Advanced C++
Category: programming
Date: 2024-04-01
Score: 5
Snippet: Advanced **C++** topics include **memory** management, pointers, and templates...
------------------------
Technologies Used

Language: C++

Data Structures: vectors, maps, unordered_map

Algorithms: inverted index, fuzzy search (Levenshtein distance), result sorting

