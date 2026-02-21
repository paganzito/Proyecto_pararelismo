#include <vector>
#include <utility>
#include "simulation.hpp"
#include <raylib.h>
#include <mpi.h>
#include <cstdlib> 
#include <ctime>

// Inicializacion de la clase
Simulation::Simulation(int width, int height, int cellSize, int humedad)
    : grid(width, height, cellSize), run(false), humedad(humedad)
{
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    SetRandomSeed(time(NULL) + rank * 1000);

    globalRows = grid.GetRows();
    cols = grid.GetColumns();
    
    // Filas que se encarga cada hilo
    localRows = globalRows / size; 
    
    // Reservar tamaño: (filas locales + 2 halos) * columnas
    int totalLocalSize = (localRows + 2) * cols;
    localGrid.resize(totalLocalSize, 0);
    localTempGrid.resize(totalLocalSize, 0);
}

// Pinta el grafo
void Simulation::Draw()
{
    if(rank == 0) {
        grid.Draw();
    }
}

//Actualiza el estado de juego con las celdas aleatorias
void Simulation::CreateRandomState()
{
    if(rank == 0) grid.FillRandom();
    ScatterData();
}

//Limpia las celdas y las deja en el estado inicial
void Simulation::ClearGrid()
{
    if(rank == 0) grid.Clear();
    ScatterData();
}


void Simulation::ScatterData()
{
    // Repartir datos desde grid (Rank 0) hacia localGrid (Todos)
    // Destino: localGrid[offset de 1 fila] para dejar espacio al Halo Superior
    MPI_Scatter(grid.GetData(), localRows * cols, MPI_INT, 
                &localGrid[1 * cols], localRows * cols, MPI_INT, 
                0, MPI_COMM_WORLD);
    
    // También copiamos a temp 
    localTempGrid = localGrid;
}
void Simulation::GatherData()
{
    // Recolectar datos desde localGrid (Todos) hacia grid (Rank 0)
    // Origen: &localGrid[1*cols] (saltamos el halo superior)
    MPI_Gather(&localGrid[1 * cols], localRows * cols, MPI_INT,
               grid.GetData(), localRows * cols, MPI_INT,
               0, MPI_COMM_WORLD);
}
void Simulation::ExchangeHalos()
{
    int topNeighbor = (rank - 1 + size) % size;
    int botNeighbor = (rank + 1) % size;

    int* myRealTop = &localGrid[1 * cols];            
    int* myRealBot = &localGrid[localRows * cols];    
    int* myHaloTop = &localGrid[0];                   
    int* myHaloBot = &localGrid[(localRows + 1) * cols]; 

    // Enviar arriba, recibir de abajo (rellena Halo Bot)
    MPI_Sendrecv(myRealTop, cols, MPI_INT, topNeighbor, 0,
                 myHaloBot, cols, MPI_INT, botNeighbor, 0,
                 MPI_COMM_WORLD, MPI_STATUS_IGNORE);

    // Enviar abajo, recibir de arriba (rellena Halo Top)
    MPI_Sendrecv(myRealBot, cols, MPI_INT, botNeighbor, 1,
                 myHaloTop, cols, MPI_INT, topNeighbor, 1,
                 MPI_COMM_WORLD, MPI_STATUS_IGNORE);
}

void Simulation::Update()
{
    if(!run) return;

    ExchangeHalos();


    for(int r = 1; r <= localRows; r++) {
        for(int c = 0; c < cols; c++) {
            UpdateCell(r, c);
        }
    }

    localGrid = localTempGrid;
}

int Simulation::CountNeighborsWithState(int r, int c)
{
    int count = 0;
    
    for(int i = -1; i <= 1; i++) {
        for(int j = -1; j <= 1; j++) {
            if(i == 0 && j == 0) continue;
            
            int nr = r + i; 
            int nc = (c + j + cols) % cols; 
            
            // Verificamos si el vecino es exactamente del tipo que buscamos
            if (localGrid[nr * cols + nc] == 3) {
                count++;
            }
        }
    }
    return count;
}

int Simulation::Random(int min, int max)
{
    return min + std::rand() % (max - min + 1);
}

void Simulation::UpdateCell(int r, int c) 
{
    int idx = r * cols + c;
    int cellValue = localGrid[idx];
    int liveNeighbors = CountNeighborsWithState(r, c);

    if(cellValue == 1) { // Gris -> Verde (2%)
        if(Random(1, 100) <= 2) localTempGrid[idx] = 0;
        else localTempGrid[idx] = 1;
    }
    else if(cellValue == 2) { // Bosque
       
        float factor = (float)liveNeighbors / 8.0f;
        if(Random(1, 100) <= (100-humedad) * factor) {
            localTempGrid[idx] = 3;
        } else {
             // Fuego espontaneo
             if(Random(1, 1000) <= 5) localTempGrid[idx] = 3;
             else localTempGrid[idx] = 2;
        }
    }
    else if (cellValue == 3){ // Fuego -> Ceniza
        localTempGrid[idx] = 1;
    }
    else { // Tierra
        if(Random(1, 100) <= 2) localTempGrid[idx] = 2;
        else localTempGrid[idx] = 0;
    }
}


