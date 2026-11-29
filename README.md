# Hospital Management System (HTML/CSS + C++ + MySQL)

## Files
```
hospital-ms/
├── main.cpp               C++ backend (routes + SQL queries)
├── httplib.h              cpp-httplib web server (single header, MIT license)
├── database.sql           Tables + ALTER queries + sample data
├── practice_queries.sql   Har topic ki example (ALTER, UPDATE, DELETE, JOINS, Algebra/Calculus)
├── templates/layout.html  HTML page layout (header, nav, footer)
└── public/style.css       CSS
```

## Database
| Table        | Keys |
|--------------|------|
| department   | PK dept_id (ALTER TABLE ... ADD PRIMARY KEY) |
| doctor       | PK doctor_id, FK dept_id → department (ON DELETE SET NULL) |
| patient      | PK patient_id, `age` ALTER TABLE ... ADD COLUMN se, CHECK constraint |
| appointment  | PK appointment_id, FK patient_id, FK doctor_id (ALTER TABLE ... ADD FOREIGN KEY, ON DELETE CASCADE) |

## Step 1: Database banana
XAMPP open karein → MySQL **Start** karein → phpMyAdmin → **Import** → `database.sql` select karein → Go.

(Ya command line: `mysql -u root -p < database.sql`)

Agar MySQL ka password `root` ke liye khali nahi hai to `main.cpp` me `DB_PASS` change karein.

## Step 2: Compile aur Run

### Windows (MSYS2)
1. https://www.msys2.org se MSYS2 install karein.
2. **MSYS2 UCRT64** terminal kholein aur yeh chalayein:
   ```
   pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-libmariadbclient
   ```
3. Project folder me ja kar compile:
   ```
   cd /c/Users/<aap-ka-naam>/Desktop/hospital-ms
   g++ -std=c++17 main.cpp -o hospital.exe -I/ucrt64/include/mariadb -lmariadb -lws2_32
   ./hospital.exe
   ```
   (Isi UCRT64 terminal se chalayein taake `libmariadb.dll` mil jaye.)

### Linux
```
sudo apt install g++ libmariadb-dev       # ya libmysqlclient-dev
g++ -std=c++17 main.cpp -o hospital $(mariadb_config --cflags --libs) -pthread
./hospital
```

## Step 3: Browser
http://localhost:8080 kholein.

## Features
- **Dashboard**: total patients/doctors/appointments, department-wise doctors (LEFT JOIN + GROUP BY), pending appointments (JOIN)
- **Patients**: add (INSERT), edit (UPDATE), delete (DELETE, appointments CASCADE se delete)
- **Doctors**: add, delete, list with department (LEFT JOIN)
- **Appointments**: book, Complete/Cancel (UPDATE), delete, status filter (WHERE), 3-table JOIN

## Code kaise kaam karta hai
1. Browser form submit karta hai (POST) → `main.cpp` ka handler chalta hai.
2. Handler form values se SQL banata hai (`mysql_real_escape_string` se escape kar ke) aur `mysql_query()` chalata hai.
3. Kaam ke baad wapis list page par redirect, saath success/error message.
4. List pages SELECT/JOIN query chala kar HTML table banate hain aur `templates/layout.html` me daal kar bhejte hain.
