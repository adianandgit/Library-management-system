# Library Management System

A comprehensive C++ based Library Management System that supports multiple user roles, book management, reservations, and fine calculations. This system is designed to simulate a real-world library environment with features like book management, user roles, reservations, and fine calculations. It provides a robust platform for managing library resources while maintaining different privileges and restrictions for various types of users.

## Overview

The Library Management System is built with a focus on user experience and efficient resource management. It handles multiple copies of books, maintains detailed borrowing histories, and implements a sophisticated reservation system. The system uses CSV files for data persistence, making it lightweight and portable while ensuring that all transaction histories and user data are preserved between sessions.

## Table of Contents
- [Features](#features)
- [System Requirements](#system-requirements)
- [Time Simulation](#time-simulation)
- [Setup Instructions](#setup-instructions)
- [File Structure](#file-structure)
- [User Roles](#user-roles)
  - [Student](#student)
  - [Faculty](#faculty)
  - [Librarian](#librarian)
- [Book Management](#book-management)
- [Borrowing Rules](#borrowing-rules)
- [Fine System](#fine-system)
- [Reservation System](#reservation-system)
- [Data Persistence](#data-persistence)

## Features

The system offers a comprehensive set of features designed to handle all aspects of library management:

- Multi-user role support with distinct privileges for Students, Faculty, and Librarians
- Complete book management system including addition, removal, and updates
- Sophisticated reservation system with automatic notifications
- Real-time fine calculation and enforcement
- Detailed borrowing history tracking for both users and books
- Dynamic status tracking for all books
- Automated report generation for library statistics
- Persistent data storage using CSV files for reliability

## System Requirements

The system is designed to be lightweight and portable, requiring minimal system resources. To run the Library Management System, you need:

- C++ compiler (supporting C++11 or later)
- File system access for CSV storage
- Terminal/Console for interface

The system has been tested on various platforms and should work on any system meeting these basic requirements.

## Time Simulation

For testing and demonstration purposes, the system currently simulates days using minutes. This allows for quick testing and demonstration of features that would normally operate on a longer timescale. The current simulation uses:

- Student borrowing period: 15 minutes (simulating 15 days)
- Faculty borrowing period: 30 minutes (simulating 30 days)
- Faculty overdue restriction: 60 minutes (simulating 60 days)
- Fine calculation: 10 rupees per minute (simulating 10 rupees per day)

This simulation can be easily modified for production use by adjusting the time constants in the code. The relevant modifications can be made in:
1. `Student::borrowBook()` method for student borrowing duration
2. `Faculty::borrowBook()` method for faculty borrowing duration
3. `Account::calculateFine()` method for fine calculations

## Setup Instructions

1. Create a directory structure:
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

2. Compile the program:
```bash
g++ -o library CS253-Assignment1.cpp
```

3. Run the program:
```bash
./library
```

## File Structure

- `CS253-Assignment1.cpp`: Main source code file
- `data/library_books.csv`: Stores book information
- `data/library_users.csv`: Stores user information
- `data/library_transactions.csv`: Tracks current borrowings
- `data/library_history.csv`: Maintains borrowing history
- `data/library_reservations.csv`: Tracks book reservations
- `data/library_report.csv`: Generated library statistics

## User Roles

The system implements a hierarchical role-based access control with three distinct user types. Each role has specific privileges and restrictions designed to maintain library order and ensure fair resource allocation.

### Student
Students are the primary users of the library system. They operate under strict borrowing limits and are subject to fines to ensure timely return of books. The system carefully tracks their borrowing history and manages their fines automatically.

- Can borrow up to 3 books
- Borrowing duration: 15 minutes
- Subject to fines for late returns (10 rupees/minute)
- Can reserve up to 4 books
- Cannot borrow new books if fine exceeds 500 rupees
- Features:
  - View/Pay fines
  - Search books
  - Borrow/Return books
  - View borrowing history
  - Reserve/Cancel reservations
  - View reservations

### Faculty
Faculty members enjoy extended privileges compared to students, reflecting their academic status and needs. They have longer borrowing periods and are exempt from fines, but are still subject to overdue restrictions to ensure book availability for others.

- Can borrow up to 5 books
- Borrowing duration: 30 minutes
- No fines for late returns
- Can reserve up to 4 books
- Cannot borrow if any book is overdue by more than 60 minutes
- Features:
  - Search books
  - Borrow/Return books
  - View borrowing history
  - Reserve/Cancel reservations
  - View reservations

### Librarian
Librarians serve as system administrators with comprehensive control over the library's resources. They cannot borrow books but have complete management access to maintain the library's collection and monitor usage patterns.

- Cannot borrow or reserve books
- Features:
  - Add new books
  - Remove books
  - Update book information
  - Search books
  - View all books
  - View book borrowing history
  - Generate library reports

## Book Management

The system implements a flexible and robust book management system that can handle multiple copies of the same book while maintaining individual tracking of each copy. Books are identified through both unique ISBNs and Book IDs, allowing for efficient management of multiple copies.

### Book Information
Each book in the system is tracked with comprehensive metadata to ensure proper identification and management. The system maintains detailed information about each book's status and availability.

- Title
- Author
- Publisher
- Year
- ISBN (unique)
- Book ID (for multiple copies)
- Category
- Status (Available/Borrowed/Reserved)

### Search Options
- Search by title
- Search by author
- Search by category
- Search by ISBN
- Search by Book ID

## Borrowing Rules

1. Students:
   - Maximum 3 books
   - 15-minute borrowing period (simulating 15 days)
   - Must clear fines before new borrowing
   - Account blocked if fine exceeds 500 rupees

2. Faculty:
   - Maximum 5 books
   - 30-minute borrowing period (simulating 30 days)
   - No fines
   - Cannot borrow with books overdue > 60 minutes (simulating 60 days)

## Fine System

The fine system is designed to encourage timely return of books and maintain fair access to library resources. It operates in real-time, automatically calculating fines based on overdue duration. The system is implemented only for students, recognizing the different needs and responsibilities of faculty members.

- Students only (Faculty exempt)
- 10 rupees per minute overdue
- Account blocked at 500 rupees
- Must return all overdue books before paying fines
- Fine calculation is real-time

## Reservation System

The reservation system ensures fair access to books that are currently borrowed. It implements a first-come-first-served queue system while maintaining reasonable limits on the number of reservations per user. The system automatically notifies users when their reserved books become available.

- Maximum 4 reservations per user
- Queue-based system
- Automatic notification on book return
- Cannot reserve available books
- Reservation status visible in book details
- First person in queue gets priority for borrowing
- Reservation automatically removed after borrowing

## Data Persistence

The system uses a robust CSV-based data persistence mechanism that ensures no data is lost between sessions. All aspects of the library system are tracked in separate CSV files, each serving a specific purpose in maintaining the system's state.

1. `library_books.csv`:
   - Book details
   - Current status
   - Due dates
   - Reservation counts

2. `library_users.csv`:
   - User IDs
   - Names
   - Roles

3. `library_transactions.csv`:
   - Current borrowings
   - Due dates
   - User IDs

4. `library_history.csv`:
   - Complete borrowing history
   - Borrow dates
   - Return dates

5. `library_reservations.csv`:
   - Current reservations
   - Reservation queues

6. `library_report.csv`:
   - Generated statistics
   - Book counts by category
   - User statistics
   - Borrowing patterns

## Important Notes

The system includes several critical features to ensure reliable operation and data integrity. These features work together to maintain consistent system state and provide a smooth user experience.

1. The system automatically saves state:
   - After each transaction
   - When users exit properly
   - Before program termination

2. Time-based features:
   - Due dates are calculated in real-time
   - Fines are calculated on-demand
   - Overdue status is checked at login

3. Multiple copies:
   - Books with same Book ID are treated as copies
   - Each copy maintains its own status
   - Reservations are managed across all copies

4. Error handling:
   - Duplicate ISBN prevention
   - Role validation
   - Borrowing limit checks
   - Fine threshold checks
   - Reservation limit checks
