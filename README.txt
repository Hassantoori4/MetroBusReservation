ONLINE METRO BUS SEAT RESERVATION SYSTEM  (C++ / SFML 3 / Windows / VS Code)
=========================================================================

FOLDER STRUCTURE
  MetroBusReservation/
    main.cpp      - complete source code (structs + functions, no classes)
    routes.txt    - id,route,departure,bus,capacity,fare
    users.txt     - id,name,username,password
    bookings.txt  - ticket,passengerId,routeId,seats,count,total,status,original,discount
    seats.txt     - routeId,40 characters (O = open, X = booked, N = not in service)
    arial.ttf     - COPY IT YOURSELF from C:\Windows\Fonts\arial.ttf into this folder
    README.txt

LOGINS
  Sample passenger : ali / ali123   (or register a new one)
  Administrator    : admin / admin123

COMPILE (MinGW g++, SFML 3 installed e.g. in C:/SFML-3.0.0 - use your own path)
  g++ -std=c++17 main.cpp -o MetroBus.exe -I"C:/SFML-3.0.0/include" -L"C:/SFML-3.0.0/lib" -lsfml-graphics -lsfml-window -lsfml-system

  MSYS2 users:  pacman -S mingw-w64-ucrt-x86_64-sfml
                g++ -std=c++17 main.cpp -o MetroBus.exe -lsfml-graphics -lsfml-window -lsfml-system

RUN
  Put next to MetroBus.exe: arial.ttf, routes.txt, users.txt, bookings.txt, seats.txt
  and the DLLs from SFML's bin folder: sfml-graphics-3.dll, sfml-window-3.dll, sfml-system-3.dll
  (MSYS2: they are already on PATH). Run from this folder:  .\MetroBus.exe
  The files are read from the current working directory, so always start the program inside this folder.

COMMON PROBLEMS
  - "arial.ttf not found"        -> copy arial.ttf into the folder you run the exe from.
  - missing sfml-*-3.dll message -> copy the 3 DLLs next to the exe.
  - "SFML/Graphics.hpp not found"-> fix the -I path; -L path for the lib folder.
  - undefined reference errors   -> your SFML build must match your g++ version (e.g. GCC 14.2 MinGW build).
  - 'sf::Event::...' errors      -> you are using SFML 2.6; this project needs SFML 3.

RULES IMPLEMENTED
  BR1 1-4 seats | BR2 no double booking | BR3 fare = route fare x seats - discount
  BR4 Student checkbox = 20% off | BR5 rows 1-2 only for passenger type Women/Children
  BR6 cancel = 80% refund, 20% kept | BR7 full bus cannot be booked
  Admin can change capacity (1-40); seats above capacity are grey (not in service).
  Revenue = active tickets + 20% kept from cancelled tickets.
  Screens: the 10 required screens + an 11th "All Bookings" screen (required by section 19).
