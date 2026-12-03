#include <iostream>
#include <sstream>
#include <stdint.h>
#include <limits.h>
#include <string>
#include <fcntl.h>
#include <unistd.h>
using namespace std;

// Disk configuration
#define DISK_SIZE (100ULL * 1024 * 1024)
#define BLOCK_SIZE 4096
#define TOTAL_BLOCKS 25600

// Inode configuration
#define TOTAL_INODES 4096
#define INODE_SIZE 128
#define INODE_TABLE_BLOCKS 128

// Disk layout (block numbers)
#define SUPERBLOCK_START 0
#define INODE_BITMAP_START 1
#define DATA_BITMAP_START 2
#define DATA_BITMAP_BLOCKS 7
#define INODE_TABLE_START 9
#define DATA_BLOCK_START 137
#define TOTAL_DATA_BLOCKS 25463

// File and directory types
#define TYPE_FILE 1
#define TYPE_DIRECTORY 2

// Directory entries
#define MAX_FILENAME_LENGTH 59
#define DIRECTORY_ENTRY_SIZE 64
#define INVALID_INODE UINT32_MAX

// Linked block allocation
#define NEXT_POINTER_SIZE 4
#define BLOCK_DATA_SIZE (BLOCK_SIZE - NEXT_POINTER_SIZE)
#define INVALID_BLOCK UINT32_MAX

// Home directory
#define HOME_INODE 0
#define HOME_DATA_BLOCK 0

// Allocation convention: one byte per entry
#define FREE 0
#define ALLOCATED 1

// Offset calculations
#define INODE_OFFSET(i) \
    ((INODE_TABLE_START * BLOCK_SIZE) + ((i) * INODE_SIZE))

#define DATA_BLOCK_OFFSET(b) \
    ((DATA_BLOCK_START + (b)) * BLOCK_SIZE)

#define INODE_BITMAP_OFFSET(i) \
    ((INODE_BITMAP_START * BLOCK_SIZE) + (i))

#define DATA_BITMAP_OFFSET(b) \
    ((DATA_BITMAP_START * BLOCK_SIZE) + (b))


// File system functions to implement separately
bool isFormatted(int fd);
bool formatDisk(int fd);

void makeDirectory(int fd, string path);
void removeDirectory(int fd, string path);
void createFile(int fd, string path);
void removeFile(int fd, string path);
void writeFile(int fd, string path, string data);
void appendFile(int fd, string path, string data);
void readFile(int fd, string path);
void listDirectory(int fd, string path);
void changeDirectory(int fd, string path);
void printWorkingDirectory();
void fileStat(int fd, string path);
void changePermissions(int fd, string path, int permissions);
void moveFile(int fd, string source, string destination);
void diskStats(int fd);
void checkFileSystem(int fd);
void tree(int fd);
void blocks(int fd, string path);

// Print command usage
void printUsage();

int main() {
    int fd = open(".vdisk.txt", O_RDWR | O_CREAT, 0644);

    if (fd < 0) {
        cout << "Failed to open .vdisk.txt\n";
        return 1;
    }

    bool formatted = isFormatted(fd);

    string line, command, path, data;

    printUsage();

    while (true) {
        cout << "MiniFS> ";
        getline(cin, line);

        if (cin.eof()) break;

        command.clear();
        path.clear();
        data.clear();

        stringstream ss(line);
        ss >> command;

        if (command.empty()) continue;

        if (command == "exit") {
            break;
        }

        if (command == "help") {
            printUsage();
            continue;
        }

        if (command == "format") {
            if (formatted) {
                string confirm;
                cout << "Formatting will delete all files. Continue? (yes/no): ";
                getline(cin, confirm);

                if (confirm != "yes") {
                    cout << "Format cancelled.\n";
                    continue;
                }
            }

            formatted = formatDisk(fd);
            continue;
        }

        if (!formatted) {
            cout << "File system not formatted. Run format first.\n";
            continue;
        }

        if (command == "mkdir") {
            ss >> path;
            makeDirectory(fd, path);
        }
        else if (command == "rmdir") {
            ss >> path;
            removeDirectory(fd, path);
        }
        else if (command == "touch") {
            ss >> path;
            createFile(fd, path);
        }
        else if (command == "rm") {
            ss >> path;
            removeFile(fd, path);
        }
        else if (command == "write") {
            ss >> path;
            getline(ss >> ws, data);
            writeFile(fd, path, data);
        }
        else if (command == "append") {
            ss >> path;
            getline(ss >> ws, data);
            appendFile(fd, path, data);
        }
        else if (command == "cat") {
            ss >> path;
            readFile(fd, path);
        }
        else if (command == "ls") {
            ss >> path;
            listDirectory(fd, path);
        }
        else if (command == "cd") {
            ss >> path;
            changeDirectory(fd, path);
        }
        else if (command == "pwd") {
            printWorkingDirectory();
        }
        else if (command == "stat") {
            ss >> path;
            fileStat(fd, path);
        }
        else if (command == "chmod") {
            int permissions;
            ss >> oct >> permissions >> path;
            changePermissions(fd, path, permissions);
        }
        else if (command == "mv") {
            string destination;
            ss >> path >> destination;
            moveFile(fd, path, destination);
        }
        else if (command == "df") {
            diskStats(fd);
        }
        else if (command == "fsck") {
            checkFileSystem(fd);
        }
        else if (command == "tree") {
            tree(fd);
        }
        else if (command == "blocks") {
            ss >> path;
            blocks(fd, path);
        }
        else {
            cout << "Unknown command.\n";
        }
    }

    close(fd);
    return 0;
}

void printUsage() {
    cout << "\n========== MiniFS ==========\n";
    cout << "Available commands:\n\n";

    cout << "format                  Format the virtual disk\n";
    cout << "mkdir <path>            Create a directory\n";
    cout << "rmdir <path>            Remove an empty directory\n";
    cout << "touch <path>            Create a file\n";
    cout << "rm <path>               Remove a file\n";
    cout << "write <path> <data>     Write data to a file\n";
    cout << "append <path> <data>    Append data to a file\n";
    cout << "cat <path>              Display file contents\n";
    cout << "ls [path]               List directory contents\n";
    cout << "cd <path>               Change directory\n";
    cout << "pwd                     Print current directory\n";
    cout << "stat <path>             Display file metadata\n";
    cout << "chmod <mode> <path>     Change permissions (octal)\n";
    cout << "mv <source> <dest>      Move or rename a file/directory\n";
    cout << "df                      Display disk statistics\n";
    cout << "fsck                    Check file system consistency\n";
    cout << "tree                    Display directory hierarchy\n";
    cout << "blocks <path>           Display allocated block chain\n";
    cout << "help                    Display available commands\n";
    cout << "exit                    Exit MiniFS\n";

    cout << "\n============================\n\n";
}

#include <vector>
#include <algorithm>
#include <stdexcept>
#include <cstring>
#include <sys/stat.h>
#include <utility>

#define FS_MAGIC 0x4D465331
#define ENTRIES (BLOCK_DATA_SIZE / DIRECTORY_ENTRY_SIZE)

struct Inode {
    uint8_t type;
    uint8_t reserved;
    uint16_t permissions;
    uint32_t size;
    uint32_t firstBlock;
};

struct DirectoryEntry {
    uint32_t inodeNumber;
    char filename[60];
};

struct Slot {
    off_t offset;
    DirectoryEntry entry;
};

string cwd = "home";


// Error checking

void require(bool condition, string message) {
    if (!condition) {
        throw runtime_error(message);
    }
}


// Basic disk operations

void readAt(int fd, void* buffer, size_t size, off_t offset) {
    require(pread(fd, buffer, size, offset) == size,
            "Disk read failed");
}

void writeAt(int fd, const void* buffer, size_t size, off_t offset) {
    require(pwrite(fd, buffer, size, offset) == size,
            "Disk write failed");
}

uint8_t readByte(int fd, off_t offset) {
    uint8_t value;
    readAt(fd, &value, sizeof(value), offset);
    return value;
}

void writeByte(int fd, off_t offset, uint8_t value) {
    writeAt(fd, &value, sizeof(value), offset);
}

uint32_t readNumber(int fd, off_t offset) {
    uint32_t value;
    readAt(fd, &value, sizeof(value), offset);
    return value;
}

void writeNumber(int fd, off_t offset, uint32_t value) {
    writeAt(fd, &value, sizeof(value), offset);
}


// Inode operations

Inode readInode(int fd, uint32_t inodeNumber) {
    require(inodeNumber < TOTAL_INODES, "Invalid inode");

    require(readByte(fd, INODE_BITMAP_OFFSET(inodeNumber))
            == ALLOCATED, "Inode not allocated");

    Inode inode;

    readAt(fd, &inode, sizeof(inode),
           INODE_OFFSET(inodeNumber));

    return inode;
}

void writeInode(int fd, uint32_t inodeNumber, Inode inode) {
    writeAt(fd, &inode, sizeof(inode),
            INODE_OFFSET(inodeNumber));
}

uint32_t allocateInode(int fd) {

    uint8_t bitmap[TOTAL_INODES];

    readAt(fd, bitmap, TOTAL_INODES,
           INODE_BITMAP_OFFSET(0));

    for (uint32_t i = 0; i < TOTAL_INODES; i++) {
        if (bitmap[i] == FREE) {

            writeByte(fd, INODE_BITMAP_OFFSET(i), ALLOCATED);

            return i;
        }
    }

    throw runtime_error("No free inodes");
}

void freeInode(int fd, uint32_t inodeNumber) {
    writeByte(fd, INODE_BITMAP_OFFSET(inodeNumber), FREE);
}


// Data block operations

uint32_t getNextBlock(int fd, uint32_t block) {
    return readNumber(fd, DATA_BLOCK_OFFSET(block));
}

void setNextBlock(int fd, uint32_t block, uint32_t next) {
    writeNumber(fd, DATA_BLOCK_OFFSET(block), next);
}

uint32_t allocateBlock(int fd, bool directory = false) {

    uint8_t bitmap[TOTAL_DATA_BLOCKS];

    readAt(fd, bitmap, TOTAL_DATA_BLOCKS,
           DATA_BITMAP_OFFSET(0));

    for (uint32_t i = 0; i < TOTAL_DATA_BLOCKS; i++) {
        if (bitmap[i] == FREE) {

            char buffer[BLOCK_SIZE] = {};

            uint32_t next = INVALID_BLOCK;

            memcpy(buffer, &next, NEXT_POINTER_SIZE);

            if (directory) {
                DirectoryEntry entry = {};
                entry.inodeNumber = INVALID_INODE;

                for (int j = 0; j < ENTRIES; j++) {
                    memcpy(buffer + NEXT_POINTER_SIZE
                           + j * DIRECTORY_ENTRY_SIZE,
                           &entry, sizeof(entry));
                }
            }

            writeAt(fd, buffer, BLOCK_SIZE,
                    DATA_BLOCK_OFFSET(i));

            writeByte(fd, DATA_BITMAP_OFFSET(i), ALLOCATED);

            return i;
        }
    }

    throw runtime_error("No free data blocks");
}

void freeBlock(int fd, uint32_t block) {
    writeByte(fd, DATA_BITMAP_OFFSET(block), FREE);
}

vector<uint32_t> getBlockChain(int fd, uint32_t block) {
    vector<uint32_t> blocks;
    vector<bool> visited(TOTAL_DATA_BLOCKS, false);

    while (block != INVALID_BLOCK) {
        require(block < TOTAL_DATA_BLOCKS, "Invalid block");

        require(readByte(fd, DATA_BITMAP_OFFSET(block))
                == ALLOCATED, "Unallocated block");

        require(!visited[block], "Cycle in block chain");

        visited[block] = true;

        blocks.push_back(block);

        block = getNextBlock(fd, block);
    }

    return blocks;
}

void freeBlockChain(int fd, uint32_t block) {
    vector<uint32_t> blocks = getBlockChain(fd, block);

    for (int i = 0; i < blocks.size(); i++) {
        freeBlock(fd, blocks[i]);
    }
}


// Formatting

bool isFormatted(int fd) {
    uint32_t magic;

    if (pread(fd, &magic, sizeof(magic), 0) != sizeof(magic)) {
        return false;
    }

    struct stat info;

    if (fstat(fd, &info) != 0) {
        return false;
    }

    return magic == FS_MAGIC && info.st_size == DISK_SIZE;
}

bool formatDisk(int fd) {
    try {
        require(ftruncate(fd, 0) == 0, "Format failed");

        require(ftruncate(fd, DISK_SIZE) == 0,
                "Disk initialization failed");

        writeByte(fd, INODE_BITMAP_OFFSET(HOME_INODE),
                  ALLOCATED);

        uint32_t block = allocateBlock(fd, true);

        Inode home = {};

        home.type = TYPE_DIRECTORY;
        home.permissions = 0755;
        home.size = 0;
        home.firstBlock = block;

        writeInode(fd, HOME_INODE, home);

        writeNumber(fd, 0, FS_MAGIC);

        cwd = "home";

        cout << "Format successful.\n";

        return true;
    }
    catch (const exception& e) {
        cout << "Error: " << e.what() << "\n";
        return false;
    }
}


// Permission checking

void checkPermission(Inode inode, int permission) {
    require((inode.permissions & permission) == permission,
            "Permission denied");
}


// Directory entry operations

vector<Slot> getEntries(int fd, Inode directory) {
    require(directory.type == TYPE_DIRECTORY,
            "Not a directory");

    vector<Slot> entries;

    vector<uint32_t> blocks =
        getBlockChain(fd, directory.firstBlock);

    for (int i = 0; i < blocks.size(); i++) {

        for (int j = 0; j < ENTRIES; j++) {

            Slot slot;

            slot.offset = DATA_BLOCK_OFFSET(blocks[i])
                          + NEXT_POINTER_SIZE
                          + j * DIRECTORY_ENTRY_SIZE;

            readAt(fd, &slot.entry, sizeof(slot.entry),
                   slot.offset);

            require(slot.entry.inodeNumber == INVALID_INODE
                    || memchr(slot.entry.filename, 0, 60),
                    "Invalid directory entry");

            entries.push_back(slot);
        }
    }

    return entries;
}

Slot findEntry(int fd, Inode directory, string name) {
    vector<Slot> entries = getEntries(fd, directory);

    for (int i = 0; i < entries.size(); i++) {
        if (entries[i].entry.inodeNumber != INVALID_INODE &&
            name == entries[i].entry.filename) {

            return entries[i];
        }
    }

    Slot result = {};

    result.offset = -1;
    result.entry.inodeNumber = INVALID_INODE;

    return result;
}

void addEntry(int fd, uint32_t parent,
              string name, uint32_t child) {

    Inode directory = readInode(fd, parent);

    require(findEntry(fd, directory, name).offset == -1,
            "Name already exists");

    require(name.size() <= MAX_FILENAME_LENGTH,
            "Filename too long");

    vector<Slot> entries = getEntries(fd, directory);

    off_t offset = -1;

    for (int i = 0; i < entries.size(); i++) {
        if (entries[i].entry.inodeNumber == INVALID_INODE) {
            offset = entries[i].offset;
            break;
        }
    }

    if (offset == -1) {

        vector<uint32_t> blocks =
            getBlockChain(fd, directory.firstBlock);

        uint32_t newBlock = allocateBlock(fd, true);

        if (blocks.empty()) {
            directory.firstBlock = newBlock;
        }
        else {
            setNextBlock(fd, blocks.back(), newBlock);
        }

        offset = DATA_BLOCK_OFFSET(newBlock)
                 + NEXT_POINTER_SIZE;
    }

    DirectoryEntry entry = {};

    entry.inodeNumber = child;

    strcpy(entry.filename, name.c_str());

    writeAt(fd, &entry, sizeof(entry), offset);

    directory.size += DIRECTORY_ENTRY_SIZE;

    writeInode(fd, parent, directory);
}

void deleteEntry(int fd, uint32_t parent, Slot slot) {
    DirectoryEntry entry = {};

    entry.inodeNumber = INVALID_INODE;

    writeAt(fd, &entry, sizeof(entry), slot.offset);

    Inode directory = readInode(fd, parent);

    directory.size -= DIRECTORY_ENTRY_SIZE;

    writeInode(fd, parent, directory);
}


// Path resolution

string normalizePath(string path) {
    require(!path.empty(), "Missing path");

    if (path == "/") {
        return "home";
    }

    if (path[0] == '/') {
        path = path.substr(1);

        if (path != "home" && path.find("home/") != 0) {
            path = "home/" + path;
        }
    }
    else if (path != "home" && path.find("home/") != 0) {
        path = cwd + "/" + path;
    }

    stringstream ss(path);

    string part;

    vector<string> parts;

    while (getline(ss, part, '/')) {

        if (part.empty() || part == ".") {
            continue;
        }

        if (part == "..") {
            if (parts.size() > 1) {
                parts.pop_back();
            }
        }
        else {
            parts.push_back(part);
        }
    }

    string result;

    for (int i = 0; i < parts.size(); i++) {

        if (i != 0) {
            result += "/";
        }

        result += parts[i];
    }

    return result;
}

uint32_t resolvePath(int fd, string path) {
    path = normalizePath(path);

    stringstream ss(path);

    string name;

    uint32_t current = HOME_INODE;

    getline(ss, name, '/');

    while (getline(ss, name, '/')) {

        Inode directory = readInode(fd, current);

        require(directory.type == TYPE_DIRECTORY,
                "Not a directory");

        checkPermission(directory, 0100);

        Slot slot = findEntry(fd, directory, name);

        require(slot.offset != -1, "Path not found");

        current = slot.entry.inodeNumber;
    }

    return current;
}

uint32_t resolveParent(int fd, string path, string& name) {
    path = normalizePath(path);

    size_t position = path.find_last_of('/');

    require(position != string::npos,
            "Cannot modify home directory");

    name = path.substr(position + 1);

    require(!name.empty(), "Invalid filename");

    require(name.size() <= MAX_FILENAME_LENGTH,
            "Filename too long");

    string parentPath = path.substr(0, position);

    uint32_t parent = resolvePath(fd, parentPath);

    Inode directory = readInode(fd, parent);

    require(directory.type == TYPE_DIRECTORY,
            "Not a directory");

    checkPermission(directory, 0300);

    return parent;
}


// File and directory creation

void createObject(int fd, string path, bool directory) {
    string name;

    uint32_t parent = resolveParent(fd, path, name);

    Inode parentInode = readInode(fd, parent);

    require(findEntry(fd, parentInode, name).offset == -1,
            "Name already exists");

    uint32_t inodeNumber = allocateInode(fd);

    Inode inode = {};

    inode.size = 0;
    inode.firstBlock = INVALID_BLOCK;

    try {
        if (directory) {
            inode.type = TYPE_DIRECTORY;
            inode.permissions = 0755;
            inode.firstBlock = allocateBlock(fd, true);
        }
        else {
            inode.type = TYPE_FILE;
            inode.permissions = 0644;
        }

        writeInode(fd, inodeNumber, inode);

        addEntry(fd, parent, name, inodeNumber);
    }
    catch (...) {
        if (inode.firstBlock != INVALID_BLOCK) {
            freeBlock(fd, inode.firstBlock);
        }

        freeInode(fd, inodeNumber);

        throw;
    }
}

void makeDirectory(int fd, string path) {
    try {
        createObject(fd, path, true);

        cout << "Directory created.\n";
    }
    catch (const exception& e) {
        cout << "Error: " << e.what() << "\n";
    }
}

void createFile(int fd, string path) {
    try {
        createObject(fd, path, false);

        cout << "File created.\n";
    }
    catch (const exception& e) {
        cout << "Error: " << e.what() << "\n";
    }
}


// File and directory deletion

bool isInside(string path, string directory) {
    return path == directory ||
           path.find(directory + "/") == 0;
}

void removeObject(int fd, string path, bool directory) {
    string name;

    uint32_t parent = resolveParent(fd, path, name);

    Inode parentInode = readInode(fd, parent);

    Slot slot = findEntry(fd, parentInode, name);

    require(slot.offset != -1, "Path not found");

    uint32_t inodeNumber = slot.entry.inodeNumber;

    Inode inode = readInode(fd, inodeNumber);

    if (directory) {
        require(inode.type == TYPE_DIRECTORY,
                "Not a directory");

        require(!isInside(cwd, normalizePath(path)),
                "Directory is currently in use");

        vector<Slot> entries = getEntries(fd, inode);

        for (int i = 0; i < entries.size(); i++) {
            require(entries[i].entry.inodeNumber == INVALID_INODE,
                    "Directory is not empty");
        }
    }
    else {
        require(inode.type == TYPE_FILE, "Not a file");
    }

    freeBlockChain(fd, inode.firstBlock);

    deleteEntry(fd, parent, slot);

    freeInode(fd, inodeNumber);
}

void removeDirectory(int fd, string path) {
    try {
        removeObject(fd, path, true);

        cout << "Directory removed.\n";
    }
    catch (const exception& e) {
        cout << "Error: " << e.what() << "\n";
    }
}

void removeFile(int fd, string path) {
    try {
        removeObject(fd, path, false);

        cout << "File removed.\n";
    }
    catch (const exception& e) {
        cout << "Error: " << e.what() << "\n";
    }
}


// Reading file contents

string getFileContents(int fd, Inode inode) {
    require(inode.type == TYPE_FILE, "Not a file");

    string data;

    uint32_t remaining = inode.size;

    vector<uint32_t> blocks =
        getBlockChain(fd, inode.firstBlock);

    for (int i = 0; i < blocks.size(); i++) {

        if (remaining == 0) {
            break;
        }

        char buffer[BLOCK_DATA_SIZE];

        uint32_t bytes = remaining;

        if (bytes > BLOCK_DATA_SIZE) {
            bytes = BLOCK_DATA_SIZE;
        }

        readAt(fd, buffer, bytes,
               DATA_BLOCK_OFFSET(blocks[i])
               + NEXT_POINTER_SIZE);

        data.append(buffer, bytes);

        remaining -= bytes;
    }

    require(remaining == 0, "Incomplete file data");

    return data;
}

void readFile(int fd, string path) {
    try {
        uint32_t inodeNumber = resolvePath(fd, path);

        Inode inode = readInode(fd, inodeNumber);

        checkPermission(inode, 0400);

        cout << getFileContents(fd, inode) << "\n";
    }
    catch (const exception& e) {
        cout << "Error: " << e.what() << "\n";
    }
}


// Writing file contents

void storeFileContents(int fd, uint32_t inodeNumber,
                       string data) {

    Inode inode = readInode(fd, inodeNumber);

    require(inode.type == TYPE_FILE, "Not a file");

    checkPermission(inode, 0200);

    require(data.size() <=
            (uint64_t) TOTAL_DATA_BLOCKS * BLOCK_DATA_SIZE,
            "File too large");

    vector<uint32_t> blocks =
        getBlockChain(fd, inode.firstBlock);

    int oldCount = blocks.size();

    int requiredBlocks =
        (data.size() + BLOCK_DATA_SIZE - 1)
        / BLOCK_DATA_SIZE;

    try {
        while (blocks.size() < requiredBlocks) {
            uint32_t block = allocateBlock(fd);

            blocks.push_back(block);
        }
    }
    catch (...) {
        for (int i = oldCount; i < blocks.size(); i++) {
            freeBlock(fd, blocks[i]);
        }

        throw;
    }

    size_t position = 0;

    for (int i = 0; i < requiredBlocks; i++) {

        size_t bytes = data.size() - position;

        if (bytes > BLOCK_DATA_SIZE) {
            bytes = BLOCK_DATA_SIZE;
        }

        writeAt(fd, data.data() + position, bytes,
                DATA_BLOCK_OFFSET(blocks[i])
                + NEXT_POINTER_SIZE);

        if (i == requiredBlocks - 1) {
            setNextBlock(fd, blocks[i], INVALID_BLOCK);
        }
        else {
            setNextBlock(fd, blocks[i], blocks[i + 1]);
        }

        position += bytes;
    }

    inode.size = data.size();

    if (requiredBlocks == 0) {
        inode.firstBlock = INVALID_BLOCK;
    }
    else {
        inode.firstBlock = blocks[0];
    }

    writeInode(fd, inodeNumber, inode);

    for (int i = requiredBlocks; i < blocks.size(); i++) {
        freeBlock(fd, blocks[i]);
    }
}

void writeFile(int fd, string path, string data) {
    try {
        uint32_t inodeNumber = resolvePath(fd, path);

        storeFileContents(fd, inodeNumber, data);

        cout << "Data written successfully.\n";
    }
    catch (const exception& e) {
        cout << "Error: " << e.what() << "\n";
    }
}

void appendFile(int fd, string path, string data) {
    try {
        uint32_t inodeNumber = resolvePath(fd, path);

        Inode inode = readInode(fd, inodeNumber);

        require(inode.type == TYPE_FILE, "Not a file");

        checkPermission(inode, 0200);

        uint64_t newSize = (uint64_t) inode.size + data.size();

        require(newSize <=
                (uint64_t) TOTAL_DATA_BLOCKS * BLOCK_DATA_SIZE,
                "File too large");

        vector<uint32_t> blocks =
            getBlockChain(fd, inode.firstBlock);

        int oldCount = blocks.size();

        require(oldCount ==
                (inode.size + BLOCK_DATA_SIZE - 1)
                / BLOCK_DATA_SIZE,
                "File size mismatch");

        int requiredBlocks =
            (newSize + BLOCK_DATA_SIZE - 1)
            / BLOCK_DATA_SIZE;

        blocks.reserve(requiredBlocks);

        try {
            while (blocks.size() < requiredBlocks) {
                blocks.push_back(allocateBlock(fd));
            }
        }
        catch (...) {
            for (int i = oldCount; i < blocks.size(); i++) {
                freeBlock(fd, blocks[i]);
            }

            throw;
        }

        size_t position = 0;

        uint32_t blockIndex = inode.size / BLOCK_DATA_SIZE;

        uint32_t offset = inode.size % BLOCK_DATA_SIZE;

        while (position < data.size()) {

            size_t bytes = data.size() - position;

            size_t available = BLOCK_DATA_SIZE - offset;

            if (bytes > available) {
                bytes = available;
            }

            writeAt(fd, data.data() + position, bytes,
                    DATA_BLOCK_OFFSET(blocks[blockIndex])
                    + NEXT_POINTER_SIZE + offset);

            position += bytes;

            blockIndex++;

            offset = 0;
        }

        for (int i = oldCount; i < requiredBlocks; i++) {

            if (i > 0) {
                setNextBlock(fd, blocks[i - 1], blocks[i]);
            }
        }

        if (!blocks.empty()) {
            inode.firstBlock = blocks[0];
        }

        inode.size = newSize;

        writeInode(fd, inodeNumber, inode);

        cout << "Data appended successfully.\n";
    }
    catch (const exception& e) {
        cout << "Error: " << e.what() << "\n";
    }
}


// List directory contents

void listDirectory(int fd, string path) {
    try {
        if (path.empty()) {
            path = cwd;
        }

        uint32_t inodeNumber = resolvePath(fd, path);

        Inode directory = readInode(fd, inodeNumber);

        require(directory.type == TYPE_DIRECTORY,
                "Not a directory");

        checkPermission(directory, 0500);

        vector<Slot> entries = getEntries(fd, directory);

        for (int i = 0; i < entries.size(); i++) {

            DirectoryEntry entry = entries[i].entry;

            if (entry.inodeNumber != INVALID_INODE) {

                Inode inode = readInode(fd, entry.inodeNumber);

                cout << entry.filename;

                if (inode.type == TYPE_DIRECTORY) {
                    cout << "/";
                }

                cout << "\n";
            }
        }
    }
    catch (const exception& e) {
        cout << "Error: " << e.what() << "\n";
    }
}


// Change current working directory

void changeDirectory(int fd, string path) {
    try {
        uint32_t inodeNumber = resolvePath(fd, path);

        Inode inode = readInode(fd, inodeNumber);

        require(inode.type == TYPE_DIRECTORY,
                "Not a directory");

        checkPermission(inode, 0100);

        cwd = normalizePath(path);
    }
    catch (const exception& e) {
        cout << "Error: " << e.what() << "\n";
    }
}

void printWorkingDirectory() {
    cout << cwd << "\n";
}


// Display inode information

void fileStat(int fd, string path) {
    try {
        uint32_t inodeNumber = resolvePath(fd, path);

        Inode inode = readInode(fd, inodeNumber);

        cout << "Inode number: " << inodeNumber << "\n";

        if (inode.type == TYPE_FILE) {
            cout << "Type: File\n";
        }
        else {
            cout << "Type: Directory\n";
        }

        cout << "Size: " << inode.size << " bytes\n";

        cout << "Permissions: "
             << oct << inode.permissions << dec << "\n";

        if (inode.firstBlock == INVALID_BLOCK) {
            cout << "First block: None\n";
        }
        else {
            cout << "First block: "
                 << inode.firstBlock << "\n";
        }
    }
    catch (const exception& e) {
        cout << "Error: " << e.what() << "\n";
    }
}


// Change permissions

void changePermissions(int fd, string path, int permissions) {
    try {
        require(permissions >= 0 && permissions <= 0777,
                "Invalid permissions");

        uint32_t inodeNumber = resolvePath(fd, path);

        Inode inode = readInode(fd, inodeNumber);

        inode.permissions = permissions;

        writeInode(fd, inodeNumber, inode);

        cout << "Permissions updated.\n";
    }
    catch (const exception& e) {
        cout << "Error: " << e.what() << "\n";
    }
}


// Move or rename a file or directory

void moveFile(int fd, string source, string destination) {
    try {
        source = normalizePath(source);

        destination = normalizePath(destination);

        string sourceName;
        string destinationName;

        uint32_t sourceParent =
            resolveParent(fd, source, sourceName);

        uint32_t destinationParent =
            resolveParent(fd, destination, destinationName);

        Inode sourceDirectory = readInode(fd, sourceParent);

        Inode destinationDirectory =
            readInode(fd, destinationParent);

        Slot sourceSlot =
            findEntry(fd, sourceDirectory, sourceName);

        require(sourceSlot.offset != -1,
                "Source not found");

        require(findEntry(fd, destinationDirectory,
                          destinationName).offset == -1,
                "Destination already exists");

        require(!isInside(destination, source),
                "Cannot move directory into itself");

        if (sourceParent == destinationParent) {

            memset(sourceSlot.entry.filename, 0, 60);

            strcpy(sourceSlot.entry.filename,
                   destinationName.c_str());

            writeAt(fd, &sourceSlot.entry,
                    sizeof(DirectoryEntry), sourceSlot.offset);
        }
        else {
            addEntry(fd, destinationParent, destinationName,
                     sourceSlot.entry.inodeNumber);

            deleteEntry(fd, sourceParent, sourceSlot);
        }

        if (isInside(cwd, source)) {
            cwd = destination + cwd.substr(source.size());
        }

        cout << "Move successful.\n";
    }
    catch (const exception& e) {
        cout << "Error: " << e.what() << "\n";
    }
}


// Disk usage statistics

void diskStats(int fd) {
    try {
        int usedInodes = 0;
        int usedBlocks = 0;

        for (int i = 0; i < TOTAL_INODES; i++) {
            if (readByte(fd, INODE_BITMAP_OFFSET(i))
                == ALLOCATED) {

                usedInodes++;
            }
        }

        for (int i = 0; i < TOTAL_DATA_BLOCKS; i++) {
            if (readByte(fd, DATA_BITMAP_OFFSET(i))
                == ALLOCATED) {

                usedBlocks++;
            }
        }

        cout << "Total inodes: " << TOTAL_INODES << "\n";

        cout << "Used inodes: " << usedInodes << "\n";

        cout << "Free inodes: "
             << TOTAL_INODES - usedInodes << "\n";

        cout << "Total data blocks: "
             << TOTAL_DATA_BLOCKS << "\n";

        cout << "Used data blocks: "
             << usedBlocks << "\n";

        cout << "Free data blocks: "
             << TOTAL_DATA_BLOCKS - usedBlocks << "\n";

        cout << "Allocated data block space: "
             << (uint64_t) usedBlocks * BLOCK_SIZE
             << " bytes\n";
    }
    catch (const exception& e) {
        cout << "Error: " << e.what() << "\n";
    }
}


// File system consistency checking

void checkFileSystem(int fd) {
    try {
        vector<int> visitedInodes(TOTAL_INODES, 0);

        vector<int> visitedBlocks(TOTAL_DATA_BLOCKS, 0);

        vector<uint32_t> pending;

        pending.push_back(HOME_INODE);

        require(readInode(fd, HOME_INODE).type == TYPE_DIRECTORY,
                "Invalid home directory");

        while (!pending.empty()) {

            uint32_t inodeNumber = pending.back();

            pending.pop_back();

            Inode inode = readInode(fd, inodeNumber);

            require(visitedInodes[inodeNumber] == 0,
                    "Duplicate inode reference");

            visitedInodes[inodeNumber] = 1;

            require(inode.type == TYPE_FILE ||
                    inode.type == TYPE_DIRECTORY,
                    "Invalid inode type");

            vector<uint32_t> blocks =
                getBlockChain(fd, inode.firstBlock);

            for (int i = 0; i < blocks.size(); i++) {

                uint32_t block = blocks[i];

                require(visitedBlocks[block] == 0,
                        "Data block shared by multiple inodes");

                visitedBlocks[block] = 1;
            }

            if (inode.type == TYPE_DIRECTORY) {

                require(!blocks.empty(),
                        "Directory has no data block");

                vector<Slot> entries = getEntries(fd, inode);

                vector<string> names;

                int count = 0;

                for (int i = 0; i < entries.size(); i++) {

                    DirectoryEntry entry = entries[i].entry;

                    if (entry.inodeNumber != INVALID_INODE) {

                        string name = entry.filename;

                        require(!name.empty() &&
                                name != "." &&
                                name != ".." &&
                                name.find('/') == string::npos,
                                "Invalid filename");

                        for (int j = 0; j < names.size(); j++) {
                            require(names[j] != name,
                                    "Duplicate filename");
                        }

                        names.push_back(name);

                        pending.push_back(entry.inodeNumber);

                        count++;
                    }
                }

                require(inode.size ==
                        count * DIRECTORY_ENTRY_SIZE,
                        "Directory size mismatch");
            }
            else {

                int requiredBlocks =
                    ((uint64_t) inode.size + BLOCK_DATA_SIZE - 1)
                    / BLOCK_DATA_SIZE;

                require(blocks.size() == requiredBlocks,
                        "File size mismatch");
            }
        }

        for (int i = 0; i < TOTAL_INODES; i++) {

            uint8_t status =
                readByte(fd, INODE_BITMAP_OFFSET(i));

            require(status == visitedInodes[i],
                    "Inode bitmap inconsistency");
        }

        for (int i = 0; i < TOTAL_DATA_BLOCKS; i++) {

            uint8_t status =
                readByte(fd, DATA_BITMAP_OFFSET(i));

            require(status == visitedBlocks[i],
                    "Data bitmap inconsistency");
        }

        cout << "File system is consistent.\n";
    }
    catch (const exception& e) {
        cout << "File system error: " << e.what() << "\n";
    }
}

// Print tree

void printTree(int fd, uint32_t inodeNumber, string prefix) {
    Inode directory = readInode(fd, inodeNumber);

    checkPermission(directory, 0500);

    vector<Slot> entries = getEntries(fd, directory);

    vector<DirectoryEntry> validEntries;

    for (int i = 0; i < entries.size(); i++) {
        if (entries[i].entry.inodeNumber != INVALID_INODE) {
            validEntries.push_back(entries[i].entry);
        }
    }

    for (int i = 0; i < validEntries.size(); i++) {
        DirectoryEntry entry = validEntries[i];

        Inode inode = readInode(fd, entry.inodeNumber);

        bool last = (i == validEntries.size() - 1);

        cout << prefix;

        if (last) {
            cout << "└── ";
        }
        else {
            cout << "├── ";
        }

        cout << entry.filename;

        if (inode.type == TYPE_DIRECTORY) {
            cout << "/\n";

            if ((inode.permissions & 0500) != 0500) {
                cout << prefix
                     << (last ? "    " : "│   ")
                     << "[Permission denied]\n";
                continue;
            }

            if (last) {
                printTree(fd, entry.inodeNumber,
                          prefix + "    ");
            }
            else {
                printTree(fd, entry.inodeNumber,
                          prefix + "│   ");
            }
        }
        else {
            cout << "\n";
        }
    }
}

void tree(int fd) {
    try {
        cout << "home/\n";

        printTree(fd, HOME_INODE, "");
    }
    catch (const exception& e) {
        cout << "Error: " << e.what() << "\n";
    }
}

// Print blocks

void blocks(int fd, string path) {
    try {
        uint32_t inodeNumber = resolvePath(fd, path);

        Inode inode = readInode(fd, inodeNumber);

        require(inode.type == TYPE_FILE, "Not a file");

        vector<uint32_t> chain =
            getBlockChain(fd, inode.firstBlock);

        uint64_t allocatedSpace =
            (uint64_t) chain.size() * BLOCK_SIZE;

        uint64_t pointerOverhead =
            (uint64_t) chain.size() * NEXT_POINTER_SIZE;

        uint64_t payloadSpace =
            (uint64_t) chain.size() * BLOCK_DATA_SIZE;

        require(inode.size <= payloadSpace,
                "Invalid file size");

        uint64_t fragmentation =
            payloadSpace - inode.size;

        cout << "Inode number: " << inodeNumber << "\n";

        cout << "File size: " << inode.size << " bytes\n";

        cout << "Allocated blocks: " << chain.size() << "\n";

        cout << "Block chain: ";

        for (int i = 0; i < chain.size(); i++) {
            cout << chain[i] << " -> ";
        }

        cout << "END\n";

        cout << "Allocated space: "
             << allocatedSpace << " bytes\n";

        cout << "Pointer overhead: "
             << pointerOverhead << " bytes\n";

        cout << "Internal fragmentation: "
             << fragmentation << " bytes\n";
    }
    catch (const exception& e) {
        cout << "Error: " << e.what() << "\n";
    }
}