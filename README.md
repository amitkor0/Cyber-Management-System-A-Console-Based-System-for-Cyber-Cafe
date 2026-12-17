# Cyber Management System (A Console-Based System for Cyber Cafe)

A console-based Cyber Cafe Management System written in C. This project manages customers, terminals, sessions, payments, and waiting queues for a cyber cafe.

## Features

- Customer management (add/list/update records)
- Terminal management
- Session tracking (start/end sessions, duration, charges)
- Payment handling
- Waiting queue management
- File-based data storage (`.dat` files)

## Project Structure

```text
.
├── src/
│   └── CyberManagementSystem_Single.c   # Main C source code
├── docs/
│   ├── Cyber Management System Proposal.pdf
│   ├── Cyber Management System Report (Final).docx
│   └── _Updated__Lab_Project_Report_Template.pdf
└── README.md
```

## Build & Run (Windows)

Using GCC (MinGW):

```bash
gcc src/CyberManagementSystem_Single.c -o CyberManagementSystem.exe
./CyberManagementSystem.exe
```

## Notes

- Compiled binaries (`.exe`, `.o`) and runtime data files (`*.dat`) are intentionally excluded from version control.
- See the `docs/` folder for the project proposal and report.
