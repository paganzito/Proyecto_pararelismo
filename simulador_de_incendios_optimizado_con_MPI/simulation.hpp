#pragma once
#include <vector>
#include "grid.hpp"
#include <cstdlib> // Necesario para rand()

class Simulation
{
    public:
        Simulation(int width, int height, int cellSize, int humedad);
        
        void Update();
        void Draw();
        
        // Control de estado
        bool IsRunning() {return run;}
        void Start() {run = true;}
        void Stop() {run = false;}
        
        // Métodos de interacción
        void CreateRandomState();
        void ClearGrid();
       
        void GatherData();
        

    private:
        // Métodos internos de MPI
        void ExchangeHalos();
        void ScatterData();
        
        
        void UpdateCell(int r, int c);
        
        int CountNeighborsWithState(int r, int c);
        
        int Random(int min, int max);

    private:
        Grid grid;      
        
        std::vector<int> localGrid;     
        std::vector<int> localTempGrid; 

        bool run;
        int humedad;
        
        int rank;
        int size;
        int globalRows; 
        int localRows;  
        int cols;
};