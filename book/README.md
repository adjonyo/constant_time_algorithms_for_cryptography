# Constant-time Algorithms for Cryptography book

Here we describe the instructions to generate a book containing 
a collection of constant time algorithms useful to develop 
constant time C code to be used in cryptographic libraries.

## To generate the book

The book can be generated in two formats: 
- PDF
- HTML (either single or multipage website)

### PDF

The documentation can be found in the `doc` folder, and it is written in latex, starting from the `main.tex` file. 
It is possible to compile it using your favourite latex editor, or with the following commands:
```
mkdir build
pdflatex -output-directory=build main.tex
bibtex build/main.aux
pdflatex -output-directory=build main.tex
pdflatex -output-directory=build main.tex
```
The output files (including the pdf) will be created in the `build` folder.

Notice that the repetition of the command `pdflatex main.tex` is to guarantee the correct creation of the references.

### HTML

#### Multi page website

The latex project can be converted to an html project using the following command:
```
make4ht -d website -a debug main.tex "index=2,3"
```
where:
  * `-d <directory>` puts all the files into a directory named `<directory>`
  * `-a debug` shows log information
  * `"index=2,3"` creates separate html files, rather than a unique html document

#### Single page website

To have the website in one page and aligned left do
```
make4ht -d website -a debug main.tex
```

#### Known bugs of make4ht

- if using the environment `quotation` 
  a DOM warning is genarated and the text is centered from that part forward.
  SOLUTION:
  To have the website in one page and aligned left again do
  - `make4ht -d website -a debug main.tex` 
  - open `main.css`
  - replace `div.center-quotation{text-align: center;}`
     with `div.center-quotation{text-align: left;}`