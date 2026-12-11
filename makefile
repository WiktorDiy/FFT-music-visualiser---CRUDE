d:
	g++ src\main.cpp -Wall -Wextra -Wshadow -L libs\glutdlls -lfreeglut -lopengl32 -lglu32 -o build\a.exe
	build\a.exe


gcc:
	gcc src\main.cpp -x c++ -Wall -Wextra -Wshadow -L libs\glutdlls -lfreeglut -lopengl32 -lglu32 -lstdc++ -o build\a.exe
	build\a.exe


fggcc:
	gcc src\main.cpp -x c++ -Wall -Wextra -Wshadow -DFREEGLUT_STATIC -I src\libs\freeglut\include -L src\libs\freeglut\lib\x64 -lfreeglut_static -lopengl32 -lglu32 -lwinmm -lgdi32 -lstdc++ -o build\a.exe
	build\a.exe