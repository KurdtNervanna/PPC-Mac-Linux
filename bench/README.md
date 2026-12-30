# The benchmark, and the table of all Macs

The program *Benchmark* tests a Mac's processor, memory, windows and 3D graphics, and gives points. It can send them to a table of all Macs, if the person there wants that. **That table has no website yet,** so for now the program has no *Send* button. Since the update 0.6.6 it says so itself, under the scores.

## What is measured

Every G4 and G5 gets exactly the same program, compiled the same way, so that the numbers can be compared. [tests](tests) lists what is measured: 17 tests in five groups. Each one checks its own result or picture, and a wrong one counts nothing, however fast it was. Points are 100 × the Mac's number ÷ the one in [reference](reference), which are round figures, about what a G5 with 2 GHz can do; a group's points are the geometric mean of its tests, and the total that of the groups. A test that a chip can't do is left out. Without 3D there is no total.

The 3D scenes need nothing newer than OpenGL 1.3, which every one of these chips has. Only the last one, "Light on each point", needs OpenGL 2.

A crash of a driver ends only the part that caused it: each part runs in a process of its own ([ppc-bench-run.c](ppc-bench-run.c)), and the window ([ppc-bench.c](ppc-bench.c)) goes on.

In a terminal: `ppc-bench --text`, or `ppc-bench --result` for the lines that would be sent.

## What is sent

Only the lines that the window shows, and only after a press on *Send*: the Mac's model, processor, memory, graphics chip, screen size and versions, and the numbers. No name, no serial number, no account. Emulated Macs, and those that are slowed down at the moment, are not taken.

## The website

[site/index.php](site/index.php) takes the results and shows the table. It needs a web server with PHP 7.4 or newer, and no database.

	site/build.sh /usr/share/ppc/models.txt FOLDER

makes the folder. Copy it to the web server, and make sure that the server may write into its `results`. Then write the page's address, which has to begin with `https://`, into a file `address` here. The next build of the program sends its results there; without that file it has no *Send* button.

- Each result is one small text file in `results`. To take one out of the table, delete its file.
- The page keeps nobody's name or address with a result. So that nobody floods the table, it remembers until midnight how many came from where, as a number that can't be turned back into an address without the day's secret beside it. The web server's own log is another matter: whether that keeps addresses is set there.
- A result is refused unless every line looks as the program writes it. That keeps rubbish out, but not somebody who invents a fast Mac.
