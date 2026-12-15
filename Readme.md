# Compression & Decompression Tool

This project is a console-based file **compression** and **decompression** tool created for my Data Structure  semester project.  
It supports multiple compression algorithms and optional password-based obfuscation.

---

## ️ Features

- **Compression Algorithms**
    - Naive Huffman
    - Huffman
    - Naive LZSS
    - LZSS (to be implemented)
    - Huffman + LZSS (to be implemented)
- **Folder compression:** give a folder path instead of a file path and the whole tree is compressed into one `compressed.ve`
- **Optional Obfuscation** for compressed output
- **Automatic File Type Detection** during decompression
- **Binary compression output:** `compressed.na`, `compressed.ye` or `compressed.ve`
- **Adaptive decompression output:** `decompressed`

---

## How to Use (Compression)

### 1. Run the Program

Compile and run the program, using the built in build button of your chosen IDE.

### 2. Enter Compression Mode
When starting the program, you will be prompted with:
````bash 
Compression? (y/n)
````
Type ````Y````  or ````y```` to enter the compression mode.

### 3. Choose your Compression Type
You will be prompted with:
````bash
Choose your compression type (1-6):
1. Naive Huffman
2. Huffman
3. Naive LZSS
4. LZSS
5. Huffman + LZSS
6. LZSS + Huffman
````
Enter a number from **1 to 6**, depending on your desired compression method.

### 4. Enter File or Folder Path
````bash
File or folder path:
````
Provide the path to the file **or folder** you want to compress, for example:
```C:\Users\Me\Documents\text.txt``` or ```C:\Users\Me\Documents\MyProject```

If the path is a folder, every file and empty sub-folder inside it is packed into a single archive
(keeping the relative paths) which is then compressed with the algorithm you picked. Symbolic links are skipped.
Quotes around the path (as added by "Copy as path") are accepted.

The program automatically loads the file and automatically extracts its extension once you hit Enter.

**Tip:**
You can quickly copy a file path by either :

- Right-click → **Copy as path**, or

- Select the file → press **Ctrl + Shift + C**

### 5. Optional Obfuscation
````bash
Obfuscate the compressed file? (n):
````
- Type ````Y```` or ````y```` to agree
- Type anything else to disagree

If obfuscation is chosen:
````bash
Password for later decryption:
````

### 6. Output
The name of the compressed file depends on what was compressed:

| Output | When |
| --- | --- |
| `compressed.na` | A file with single compression (types 1-4) |
| `compressed.ye` | A file with double compression (types 5-6) |
| `compressed.ve` | A folder, with any compression type |

It will usually be located in the  ````cmake-build-debug```` folder.

---
## How to use (Decompression)

### 1. Run the Program

Compile and run the program, using the built in build button of your chosen IDE.

### 2. Enter Decompression Mode
When starting the program, you will be prompted with:
````bash 
Compression? (y/n)
````
Type ````N````  or ````n```` to enter the decompression mode.

### 3. Enter Path to Compressed File
````bash
File Path:
````

Provide the path to the compressed file. Only files ending in `.na`, `.ye` or `.ve` are accepted.

The program reads the first byte to identify the compression type.
If the file is obfuscated:

````bash
The file has been detected to be obfuscated. Please enter password:
````
Enter the password used during compression. Failure to provide the correct password will lead to a corrupted/empty decompressed file.

### 4. Output
A decompressed file is written to:
````decompressed.[original file extension]````

If the compressed file was a **folder**, it is restored into:
````decompressed_folder/````
(the folder's contents are placed directly inside it, so your original folder is never overwritten).

If decompression fails (corrupt file or wrong password), an error is printed and no output file is written.

---
## Notes

- The Huffman formats store the original size, so padding bits at the end of the stream are ignored. Files compressed with
  earlier versions of this program cannot be decompressed by this version.
- The compressed format supports inputs up to 4 GB.
