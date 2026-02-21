#include <vector>
#include <utility>
#include "simulation.hpp"
#include <raylib.h>
#include <omp.h>
#include <random>
#include <ctime>

void Simulation::Draw()
{
    grid.Draw();
}

void Simulation::SetCellValue(int row, int column, int value)
{
    grid.SetValue(row, column, value);
}

int Simulation::CountLiveNeighbors(int row, int column)
{
    int liveNeighbors = 0;

    //optimización necesaria para paralelizar el bucle en Update (variable estáticay constante que requiere de solo accesos de lectura y por tanto su acceso no implica condiciones de carrera)
    static const int offsets[8][2] =
    {
        {-1, 0}, // Directly above
        {1, 0},  // Directly below
        {0, -1}, // To the left
        {0, 1},  // To the right
        {-1, -1},// Diagonal upper left
        {-1, 1}, // Diagonal upper right
        {1, -1}, // Diagonal lower left
        {1, 1}   // Diagonal lower right
    };

    for(int k = 0; k < 8; k++)
    {
        int neighborRow = (row + offsets[k][0] + grid.GetRows()) % grid.GetRows();
        int neighborColumn = (column + offsets[k][1] + grid.GetColumns()) % grid.GetColumns();
        if(grid.GetValue(neighborRow, neighborColumn) == 3){
            liveNeighbors+=8;
        }
        
    }
    return liveNeighbors;
}

void Simulation::Update()
{
    if(IsRunning())
    {
        int rows = grid.GetRows();
        int cols = grid.GetColumns();

        // pararelización recursiva del bucle
        #pragma omp parallel
        {
            // generación de un número aleatorio local para cada hilo (se evita la condición de carrera que producirían todos los hilos llamando a un random value)
            std::mt19937 gen(omp_get_thread_num() + time(NULL));
            std::uniform_int_distribution<> dis100(1, 100); // distribuciones de 100 números enteros en el rango
            std::uniform_int_distribution<> dis100_2(1, 100);

            //optimizar sobre los bucles for
            #pragma omp for collapse(2) 
            for(int row = 0; row < rows; row++)
            {
                for(int column = 0; column < cols; column++)
                {
                    int liveNeighbors = CountLiveNeighbors(row, column);        
                    int cellValue = grid.GetValue(row, column);
                    
                    if(cellValue == 1) {
                        if(dis100(gen) <= 4) // número aleatorio de la distribucion
                            tempGrid.SetValue(row, column, 0);
                        else
                            tempGrid.SetValue(row, column, 1);
                    }
                    else if(cellValue == 2)
                    {
                        if(dis100(gen) <= (100 - humedad) * (liveNeighbors / 8.0))
                        {
                            tempGrid.SetValue(row, column, 3);
                        }
                        else
                        {
                            if(dis100_2(gen) <= 5)
                                tempGrid.SetValue(row, column, 3);
                            else
                                tempGrid.SetValue(row, column, 2);
                        }
                    }
                    else if (cellValue == 3){
                        tempGrid.SetValue(row, column, 1);
                    }
                    else
                    {
                        if(dis100(gen) <= 4)
                            tempGrid.SetValue(row, column, 2);
                        else
                            tempGrid.SetValue(row, column, 0);
                    }
                }
            }
        }
        grid = tempGrid;
    }
}


void Simulation::ClearGrid()
{
    if(!IsRunning())
    {
        grid.Clear();
    }
}

void Simulation::CreateRandomState()
{
    if(!IsRunning())
    {
        grid.FillRandom();
    }
}

void Simulation::ToggleCell(int row, int column)
{
    if(!IsRunning())
    {
        grid.ToggleCell(row, column);
    }
}
void Simulation::ToggleCellFire(int row, int column)
{
    if(!IsRunning())
    {
        grid.ToggleCellFire(row, column);
    }
}

