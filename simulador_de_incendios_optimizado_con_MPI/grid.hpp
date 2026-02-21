#pragma once
#include <vector>

class Grid
{
    public:
        Grid(int width, int height, int cellSize);
        
        void Draw();
        void SetValue(int row, int column, int value);
        int GetValue(int row, int column);
        bool IsWithinBounds(int row, int column);
        
        void FillRandom();
        void Clear();
        
        // Métodos para acceso directo a memoria 
        int* GetData();
        int GetSize();

        int GetRows() const { return rows; }
        int GetColumns() const { return columns; } 

    private:
        int rows;
        int columns;
        int cellSize;
        std::vector<int> cells; // Vector 1D plano
};