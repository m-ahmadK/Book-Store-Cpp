# Smart Bookstore

A single-process C++17 console exercise. Customers browse, search and buy books. Administrators maintain the catalog and review sales.

## Build and test

Use a C++17 compiler, OpenSSL 3 development headers and libcrypto. The following commands use GCC and Python 3 from the repository root.

```sh
g++ -std=c++17 -Wall -Wextra BookStore.cpp -lcrypto -o store
python3 -m unittest discover -s tests -v
./store --setup
./store
```

On Windows use a matching MinGW-w64 OpenSSL installation and run `./store.exe`. The automated tests create their own temporary directories and do not need a configured account.

## Demonstration

Run setup once per working directory. Choose a demo-only password of at least ten characters. Input is visible. Setup saves a random salt and PBKDF2-HMAC-SHA256 verifier in .bookstore-admin. Use the administrator name `ahmad`. For a reset, close the program and move the existing verifier to a protected backup before running setup again. Anyone with write access to this folder controls the demo.

Use customer menu 2, then option 1 for inventory or 2 to purchase by exact title. The first matching title is used. BOOKSTORE.txt stores title, author, price and quantity. Commas are unsupported inside fields. SALES_REPORT.txt records title, quantity and amount.

Run one instance at a time. Keep the working directory writable. A sale stages both files and creates .purchase-pending before replacing either file. If interrupted, leave the marker and .new files in place and restart in the same folder to finish the sale. Use separate copies of the data for demonstrations.
