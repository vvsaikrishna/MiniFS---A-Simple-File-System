# MiniFS - A Simple File System

## Overview

MiniFS is a simple file system implemented in C++ as an Operating Systems academic project. It simulates a disk using a single file (`.vdisk.txt`) and provides a command-line interface for performing basic file and directory operations.

The main objective of this project is to understand how file systems manage files, directories, metadata, disk space and block allocation.

## Features

- File and directory creation and deletion
- Reading, writing and appending file contents
- Hierarchical directories and path resolution
- Inode and data block allocation using bitmaps
- Linked block allocation
- Basic file and directory permissions
- Persistent storage across program executions
- Disk usage statistics and file system consistency checking
- Directory tree and allocated block visualization

## Disk Layout

The virtual disk has a size of 100 MiB and a block size of 4096 bytes.

| Region | Block numbers |
| --- | --- |
| Superblock | 0 |
| Inode bitmap | 1 |
| Data bitmap | 2-8 |
| Inode table | 9-136 |
| Data blocks | 137-25599 |

The file system supports 4096 inodes and 25463 data blocks. Each inode stores the object type, permissions, size and first data block number. Each data block reserves 4 bytes for the next block pointer and 4092 bytes for its payload. Allocation bitmaps use one byte per entry.

## Compilation and Execution

Requirements: Linux or WSL with a C++17 compiler.

```bash
g++ -std=c++17 minifs_clean.cpp -o minifs
./minifs
```

The virtual disk file is created automatically if it does not exist. Run `format` before using a new disk. Formatting an existing disk deletes its contents.

## Supported Commands

| Command | Description |
| --- | --- |
| `format` | Initialize the virtual disk |
| `mkdir <path>` | Create a directory |
| `rmdir <path>` | Remove an empty directory |
| `touch <path>` | Create an empty file |
| `rm <path>` | Remove a file |
| `write <path> <data>` | Replace file contents |
| `append <path> <data>` | Append data to a file |
| `cat <path>` | Display file contents |
| `ls [path]` | List directory contents |
| `cd <path>` | Change the current directory |
| `pwd` | Print the current directory |
| `stat <path>` | Display inode metadata |
| `chmod <mode> <path>` | Change permissions (octal) |
| `mv <source> <dest>` | Move or rename a file or directory |
| `df` | Display disk usage statistics |
| `fsck` | Check file system consistency |
| `tree` | Display the directory hierarchy |
| `blocks <path>` | Display a file's allocated block chain |
| `help` | Display available commands |
| `exit` | Exit MiniFS |

## Example Usage

```text
format
mkdir docs
cd docs
touch notes.txt
write notes.txt Hello MiniFS
append notes.txt !
cat notes.txt
stat notes.txt
blocks notes.txt
cd /
tree
df
fsck
exit
```

## Limitations

- Only owner permission bits are enforced; multiple users are not supported.
- Appending currently reads and rewrites the entire file.
- The consistency checker detects errors but does not repair them.
- Concurrent access and crash recovery are not implemented.

## Conclusion

This project demonstrates basic operating system file system concepts by implementing a persistent virtual file system using inodes, allocation bitmaps, directory entries and linked block allocation.
