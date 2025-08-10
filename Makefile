OUTPUT_DIR:=./bin

LIBS=-lssl -lcrypto

all: skit files

init: skit files
	cd bin && ./skit init && cd ..

add: skit files
	cd bin && ./skit add ./skit.c && cd ..

skit: skit.c
	mkdir -p ${OUTPUT_DIR}
	gcc skit.c ${LIBS} -o ${OUTPUT_DIR}/skit

files: skit.c
	rm ${OUTPUT_DIR}/skit.c; cp skit.c ${OUTPUT_DIR}