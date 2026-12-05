#pragma once


struct CellRaw {
    int x;
    int y;
};

struct Cell {
    CellRaw loc;
    int     target;
};
