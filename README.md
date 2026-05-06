[![Review Assignment Due Date](https://classroom.github.com/assets/deadline-readme-button-22041afd0340ce965d47ae6ef1cefeee28c7c493a6346c4f15d667ab976d596c.svg)](https://classroom.github.com/a/oX1fPKb5)

Implemented Commands:

ls - lists all the files in the current or specified directory. Support flags -a and -l.

mkdir - creates a directory

rmdir - removes a directory

cd - changes the current working directory according to the specified path, or to the home directory if no argument is given. Support . and ..

pwd - prints the current working directory

touch - creates an empty file

cat - displays the content of one or more files to the output.

rm - deletes a file

stat - reports the system information for a file

mv - renames a file or directory

echo

Redirection

chmod - changes the permissions mode of a file. Support absolute mode and symbolic mode.

Allow users to pass paths


Current Bugs/Limitations:

Errors: vnode contains invalid node information - didn't handle case

Didn't handle ENXIO for f_seek - did not implement SEEK_DATA

mv doesn't move files, just renames (may be fine)

chmod errors


Did Not Implement:

    f_mount: mount a specified file system into your directory tree at a specified location.

    f_umount: unmount a specified file system

    File can be more then one block size (although f_remove and f_rmdir does handle it)

Previous Bugs/Limitations:

f_write getting stale data - fixed with fflush

Touch dealing with files already created  - added a check

mv didn't check if the destination name already exists - added a check

redirection has bugs - commands falling to execp - cannot alloc inode when creating file when I run this command - ex: ls dir > output.txt - fixed with rewriting commands to run specifically with redirection code, adding in fflush, and updating method to find path

redirection ls doesn't check for flags - handled this

File Descriptor Leak - Passing in 0 in f_remove, but alloc_fd recognizes it as a fd return. I decided to use -1 in f_remove instead of 0

f_open - leak (saw once) - freed the allocated inode if allocating a data block fails

vnode permissions weren't updating after using chmod - updated inode mode





