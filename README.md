# stockopoly

A classic monopoly game with a stock market!
Made by Thomas Alday, Aaron Nelson, Priscilla Gomez, and Mohammad Aldousari

You will need CMake 3.23 or newer and a C++ compiler. On windows, install Visual Studio with the C++ workload. On linux you also need the X11, OpenGL, FreeType and udev development packages.

The first build needs internet because CMake downloads SFML and a JSON library.

For linux run:

```
cmake -S . -B build
cmake --build build
```

for windows run these from powershell:

```
cmake -S . -B build
cmake --build build --config Release
```

Run the program with:

```
cd build
./StockopolyClient
```

make sure you're in the build folder.

for windows:

```
cd build\Release
.\StockopolyClient.exe
```

The game works on the same wifi with no extra setup, and uses port 7777 to connect to the host's computer. If you are on a different network you will need to use an application like Tailscale to connect to the same virtual network if you want to play with people.

The host creates a room and gets a 5 character room code. Players need that code and the host's address to join.

If you are on the same wifi, you can use the host's local address, for example:

```
192.168.x.x
```

If you are on windows you will need to allow the program through your firewall. Most likely it will prompt you when you try to host a lobby.

If you are on different wifi and using tailscale or a similar application, everyone will need to have that application installed, and everyone needs to join the same tailnet (or similar net). Then, the host will create the room and give out their tailscale address (or similar address) and the room code. For tailscale, the address starts with 100. Players will enter that address and the room code when joining the room.

Demo Video:

<https://youtu.be/-VLlOPqTKGk>
