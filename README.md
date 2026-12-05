# Store Inventory and Multi-Batch Pricing System

## Project Description

This project is a store inventory management system implemented in C.

It supports product management, multi-batch inventory tracking, shopping carts, checkout, promotions, gift rewards, and file operations.

## Requirements

- GCC compiler
- GNU Make

## Compilation

Open a terminal in the project directory and run:

```bash
make
```

This compiles the source files and generates `inventory.exe` on Windows.

Alternatively, compile the program manually:

```bash
gcc -std=c11 -Wall -Wextra main.c store.c file.c cart.c -o inventory -lm
```

## Execution

On Windows PowerShell:

```powershell
.\inventory.exe
```

On MSYS2 UCRT64 terminal:

```bash
./inventory.exe
```

## Project Structure

| File | Description |
|---|---|
| `main.c` | Main program and command processing |
| `store.c` | Product and inventory management |
| `cart.c` | Shopping cart and checkout operations |
| `file.c` | File import, saving, and loading |
| `store.h` | Shared data structures and function declarations |
| `Makefile` | Build configuration |
| `stock.txt` | Sample inventory data |
| `tests/` | Public test cases |

## Testing

The program was tested using the 10 public test cases (P01–P10), and all 10 tests passed.