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

Did Not Implement:

f_mount: mount a specified file system into your directory tree at a specified location.

f_umount: unmount a specified file system

Bugs:
File Descriptor Leak - Passing in 0 in f_remove, but alloc_fd recognizes it as a fd return
f_write getting stale data - fixed with fflush



