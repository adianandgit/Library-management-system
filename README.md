# Library Management System

A C++-based Library Management System that simulates real-world library operations through object-oriented design. The application supports multiple user roles, book circulation, reservation handling, fine management, and persistent storage using CSV files. It is designed to demonstrate fundamental OOP concepts while providing a complete library workflow.

---

# Overview

This project provides a lightweight yet feature-rich library management solution capable of handling multiple copies of books, maintaining transaction histories, enforcing borrowing policies, and managing reservations. Data is stored in CSV files, allowing the application to preserve records across program executions without requiring a database.

---

# Contents

* Features
* Requirements
* Time Simulation
* Installation
* Project Structure
* User Roles
* Book Catalog
* Borrowing Policy
* Fine Management
* Reservation Workflow
* Data Storage

---

# Features

The system includes the following capabilities:

* Role-based access for Students, Faculty, and Librarians
* Complete book inventory management
* Reservation queue with automatic allocation
* Dynamic fine computation
* Borrowing and return history tracking
* Live availability status for every book
* Library statistics and report generation
* Persistent CSV-based storage

---

# Requirements

To build and execute the application, you need:

* A compiler supporting **C++11** (or newer)
* Read/write access to the filesystem
* A terminal or command-line environment

The project is platform-independent and can be compiled on any operating system with a standard C++ compiler.

---

# Time Simulation

To simplify testing, the project compresses days into minutes. This makes it possible to test borrowing periods and overdue functionality quickly.

Current simulation values:

* Student loan period → **15 minutes** (represents 15 days)
* Faculty loan period → **30 minutes** (represents 30 days)
* Faculty overdue restriction → **60 minutes** (represents 60 days)
* Fine rate → **₹10 per minute** (represents ₹10 per day)

To adapt the system for actual deployment, modify the following methods:

* `Student::borrowBook()`
* `Faculty::borrowBook()`
* `Account::calculateFine()`

---

# Installation

### Directory Layout

```
Library-Management-System/
├── CS253-Assignment1.cpp
└── data/
    ├── library_books.csv
    ├── library_users.csv
    ├── library_transactions.csv
    ├── library_history.csv
    ├── library_reservations.csv
    └── library_report.csv
```

### Compile

```bash
g++ -o library CS253-Assignment1.cpp
```

### Execute

```bash
./library
```

---

# Project Structure

| File                       | Description                  |
| -------------------------- | ---------------------------- |
| `CS253-Assignment1.cpp`    | Main application source      |
| `library_books.csv`        | Stores catalog information   |
| `library_users.csv`        | Stores registered users      |
| `library_transactions.csv` | Active borrow records        |
| `library_history.csv`      | Historical transactions      |
| `library_reservations.csv` | Reservation queue            |
| `library_report.csv`       | Generated library statistics |

---

# User Roles

The application follows a role-based hierarchy where each user category has different permissions.

## Student

Students can borrow books under fixed limits and are subject to overdue fines.

**Limits**

* Maximum 3 borrowed books
* Borrowing duration: 15 minutes
* Maximum 4 active reservations
* Borrowing blocked if outstanding fine exceeds ₹500

**Available Operations**

* Search books
* Borrow and return books
* Reserve or cancel reservations
* View reservation list
* View borrowing history
* View and pay fines

---

## Faculty

Faculty members receive extended borrowing privileges and are exempt from monetary fines.

**Limits**

* Maximum 5 borrowed books
* Borrowing duration: 30 minutes
* Maximum 4 reservations
* Borrowing disabled if any book remains overdue for more than 60 minutes

**Available Operations**

* Search books
* Borrow and return books
* Manage reservations
* View borrowing history

---

## Librarian

Librarians act as administrators responsible for maintaining library resources.

**Permissions**

* Add books
* Delete books
* Update book information
* Search inventory
* View complete catalog
* Access borrowing history
* Generate library reports

Librarians cannot borrow or reserve books.

---

# Book Catalog

Each title is maintained with complete metadata while supporting multiple physical copies.

Stored information includes:

* Title
* Author
* Publisher
* Publication Year
* ISBN
* Book ID
* Category
* Current Status

### Search Options

Users can locate books using:

* Title
* Author
* Category
* ISBN
* Book ID

---

# Borrowing Policy

### Students

* Borrow up to 3 books
* Loan duration of 15 minutes
* Outstanding fines must be cleared before additional borrowing
* Accounts are blocked if fines exceed ₹500

### Faculty

* Borrow up to 5 books
* Loan duration of 30 minutes
* No overdue fines
* Borrowing restricted if any borrowed book exceeds the overdue limit

---

# Fine Management

Late fees apply only to student accounts.

Features include:

* Automatic real-time fine calculation
* ₹10 charged for every overdue minute
* Borrowing blocked after ₹500 accumulated fine
* Overdue books must be returned before fine payment
* Fine status updated whenever accessed

Faculty members are exempt from fines.

---

# Reservation Workflow

The reservation system enables fair allocation of books that are currently unavailable.

Key characteristics:

* Maximum of 4 reservations per user
* Queue-based allocation
* Priority assigned in order of reservation
* Automatic notification after book return
* Reservation removed once the user borrows the book
* Available books cannot be reserved

---

# Data Storage

The application persists all information using separate CSV files.

### `library_books.csv`

* Book metadata
* Availability
* Due dates
* Reservation counts

### `library_users.csv`

* User information
* Roles
* User IDs

### `library_transactions.csv`

* Active loans
* Due dates
* Borrower information

### `library_history.csv`

* Complete borrowing records
* Borrow timestamps
* Return timestamps

### `library_reservations.csv`

* Reservation queue
* Active reservations

### `library_report.csv`

* Library analytics
* Category-wise statistics
* User statistics
* Borrowing trends

---

# Additional Information

To maintain consistency and reliability, the application incorporates several safeguards.

### Automatic Saving

Data is written to storage:

* After every transaction
* During normal program exit
* Before application termination

### Time-Based Processing

The system automatically:

* Calculates due dates
* Computes overdue fines
* Checks overdue status during login

### Multiple Copy Support

* Multiple copies may share the same Book ID
* Each copy maintains an independent availability status
* Reservations are coordinated across all copies

### Validation & Error Handling

The application validates:

* Duplicate ISBN entries
* User role permissions
* Borrowing limits
* Fine thresholds
* Reservation limits
* Invalid operations
