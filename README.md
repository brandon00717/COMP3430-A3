# COMP 3430 - Assignment 3: FAT32 File System Reader

**Name:** Brandon Narine

**Student Number:** 7894367

**Course:** COMP 3430, Section A01

**Instructor:** Saulo dos Santos

## Compilation

To build the executable:
```bash
    make clean
    make
```
To clean up compiled files:
```bash 
    make clean
```

## Usage

### 1. Drive Information (`info`)

**Command:**
```
./main <imagename> info
```

### 2. Directory Listing (`list`)

**Command:**
```
./main <imagename> list
```

### 3. File Extraction (`get`)

**Command:**
```
./main <imagename> get <path/to/file>
```
*(Note: Extracted files are placed in a newly created `output/` folder in your current working directory).*

