# The benchmark, and the table of all Macs

The program *Benchmark* tests a Mac's processor, memory, windows and 3D graphics, and gives points. It can send them to a table of all Macs, if the person there wants that. Since the update 0.6.10 it has a *Send Scores* button, and the table is at https://ppcbench.duckdns.org/. It is a small server: it may take a moment, or a second try, until it answers.

## What is measured

Every G4 and G5 gets exactly the same program, compiled the same way, so that the numbers can be compared. [tests](tests) lists what is measured: 17 tests in five groups. Each one checks its own result or picture, and a wrong one counts nothing, however fast it was. Points are 100 × the Mac's number ÷ the one in [reference](reference), which are round figures, about what a G5 with 2 GHz can do; a group's points are the geometric mean of its tests, and the total that of the groups. A test that a chip can't do is left out. Without 3D there is no total.

The 3D scenes need nothing newer than OpenGL 1.3, which every one of these chips has. Only the last one, "Light on each point", needs OpenGL 2.

A crash of a driver ends only the part that caused it: each part runs in a process of its own ([ppc-bench-run.c](ppc-bench-run.c)), and the window ([ppc-bench.c](ppc-bench.c)) goes on.

In a terminal: `ppc-bench --text`, or `ppc-bench --result` for the lines that would be sent.

## What is sent

Only the lines that the window shows, and only after a press on *Send*: the Mac's model, processor, memory, graphics chip, screen size and versions, and the numbers. No name, no serial number, no account. Emulated Macs, and those that are slowed down at the moment, are not taken. If the page doesn't answer, the program tries six times, for about a minute; after that the scores are still in the window for another try.

## The website

[site/index.php](site/index.php) takes the results and shows the table. It needs a web server with PHP 7.4 or newer, and no database.

	site/build.sh /usr/share/ppc/models.txt FOLDER

makes the folder. Copy it to the web server, and make sure that the server may write into its `results`. Then write the page's address, which has to begin with `https://`, into a file `address` here. The next build of the program sends its results there; without that file it has no *Send* button.

**On a TrueNAS server** (24.10 or newer), or with Docker Compose from 2.23.1 on, it can be an app of its own:

	site/truenas.sh /usr/share/ppc/models.txt ppc-benchmark.yaml

puts the page and all its settings into that one file.

1. Make a dataset `ppc-benchmark`, and put the name of its pool into the line `source:` of the file.
2. *Apps*, *Discover Apps*, the menu with the three dots, *Install via YAML*: paste the file there. The page is then at port 32081 of the server.
3. Let a proxy with a certificate lead from a public name to that port. It has to hand on `X-Forwarded-For`, as most do, and its own log should be off for this name, as the page promises that no address is kept.

Tried with Docker Compose 2.40 and nginx in front, and on TrueNAS 25.10. If the app does not start, the reason is in `/var/log/app_lifecycle.log` there; `bind source path does not exist` means that the dataset is missing or the name of the pool is wrong (capitals count).

- Each result is one small text file in `results`. To take one out of the table, delete its file.
- The page keeps nobody's name or address with a result. So that nobody floods the table, it remembers until midnight how many came from where, as a number that can't be turned back into an address without the day's secret beside it. The web server's own log is another matter: whether that keeps addresses is set there.
- A result is refused unless every line looks as the program writes it. That keeps rubbish out, but not somebody who invents a fast Mac.
