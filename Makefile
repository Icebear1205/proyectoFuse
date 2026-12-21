EXEC=myfs
MKFS=mkfs_myfs
DIR=mount_point
FILE=disco.img
SIZE=64

fuse_flags= -D_FILE_OFFSET_BITS=64 -lfuse -pthread

OBJ= src/main.o \
     src/myfs_ops.o \
     src/disk_access.o \
     src/herramientas/path_utils.o \
     src/herramientas/bitmap_utils.o \
     src/herramientas/inode_utils.o \
     src/herramientas/datablock_utils.o \
     src/herramientas/dentry_utils.o

HEADERS= $(wildcard include/*.h) \
         $(wildcard include/utils/*.h) \
         $(wildcard include/fs_objects/*.h)

.PHONY: all format mount umount debug clean

all: $(EXEC) $(MKFS)

$(EXEC): $(OBJ)
	gcc -g -o $@ $^ ${fuse_flags}
	mkdir -p $(DIR)

$(MKFS): src/mkfs_myfs.c $(HEADERS)
	gcc -g -Wall -Wextra -D_FILE_OFFSET_BITS=64 -o $@ $<

%.o: %.c $(HEADERS)
	gcc -g -Wall -Wextra -Iinclude -c -o $@ $< ${fuse_flags}

format: $(MKFS)
	./$(MKFS) $(FILE) $(SIZE)

mount: $(EXEC)
	mkdir -p $(DIR)
	./$(EXEC) $(FILE) $(DIR) -s

debug: $(EXEC)
	mkdir -p $(DIR)
	./$(EXEC) $(FILE) $(DIR) -d -s

umount:
	fusermount -u $(DIR)

clean:
	rm -f $(EXEC) $(MKFS) $(OBJ)
	rmdir $(DIR)