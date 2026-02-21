#include <raylib.h>
#include <iostream>
#include "simulation.hpp"
#include <chrono>
#include <mpi.h>

int main(int argc, char* argv[])
{
    MPI_Init(&argc, &argv);

    int rank; //identificador del proceso
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);

    //Falta de argumento
    if (argc < 6) {
        if(rank == 0){
            std::cout << "Uso: " << argv[0] << " <Anchura> <Altura> <TamanoCelda> <NumeroIteraciones> <Humedad>" << std::endl;
            std::cout << "Ejemplo: " << argv[0] << " 800 600 10" << std::endl;
            MPI_Finalize();
        }
        
        return 1; 
    }

    Color GREY = {29, 29, 29, 255};
    const int WINDOW_WIDTH = std::stoi(argv[1]);
    const int WINDOW_HEIGHT = std::stoi(argv[2]);
    const int CELL_SIZE = std::stoi(argv[3]);
    const int LIMIT_ITERATIONS = std::stoi(argv[4]);
    const int HUMEDAD = std::stoi(argv[5]); //0-100
    
    
    //int FPS = 8;
    //SetTargetFPS(FPS);

   
    if(rank == 0){
        InitWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "Game of Life");
    }

    
    Simulation simulation{WINDOW_WIDTH, WINDOW_HEIGHT, CELL_SIZE, HUMEDAD};


    
    bool quit = false;
    bool runningBenchmark = false;
    int currentIteration = 0;

  
    auto inicio = std::chrono::steady_clock::now();

    //Simulacion
    while(!quit) 
    {   
        bool shouldReset = false;
        bool shouldClear = false;

        if (rank == 0){
            //Cierre de ventana
            if(WindowShouldClose()) quit = true;

            //Comienzo de la prueba
            if (runningBenchmark)
            {
            currentIteration++;

                //Fin
                if (currentIteration >= LIMIT_ITERATIONS)
                {
                    auto fin = std::chrono::steady_clock::now();
                    auto duracion = std::chrono::duration_cast<std::chrono::milliseconds>(fin - inicio);
                    runningBenchmark = false;
                    std::cout << "Tiempo transcurrido: " << duracion.count() << " ms" << std::endl;
                    quit = true;
                }
            }
            
            if(IsKeyPressed(KEY_ENTER)) {
                SetWindowTitle("Game of Life is running ...");
                runningBenchmark = true;
                simulation.Start();
                inicio = std::chrono::steady_clock::now();
            }
            if(IsKeyPressed(KEY_SPACE)) {
                SetWindowTitle("Game of Life has stopped.");
                simulation.Stop();
            }
            if(IsKeyPressed(KEY_R)) shouldReset = true;
            if(IsKeyPressed(KEY_C)) shouldClear = true;
            
            BeginDrawing();
            ClearBackground(GREY);
            simulation.Draw();
            EndDrawing();
        }
        
        

        // Sincronizar salida
        MPI_Bcast(&quit, 1, MPI_CXX_BOOL, 0, MPI_COMM_WORLD);
        if(quit) break;

        // Sincronizar RESET (Tecla R)
        MPI_Bcast(&shouldReset, 1, MPI_CXX_BOOL, 0, MPI_COMM_WORLD);
        if(shouldReset) {
            simulation.CreateRandomState(); // Ahora TODOS llaman a esto
        }

        // Sincronizar CLEAR (Tecla C)
        MPI_Bcast(&shouldClear, 1, MPI_CXX_BOOL, 0, MPI_COMM_WORLD);
        if(shouldClear) {
            simulation.ClearGrid(); // Ahora TODOS llaman a esto
        }

        // Sincronizar Start/Stop
        bool isRunning = simulation.IsRunning();
        MPI_Bcast(&isRunning, 1, MPI_CXX_BOOL, 0, MPI_COMM_WORLD);
        if(isRunning && !simulation.IsRunning()) simulation.Start();
        if(!isRunning && simulation.IsRunning()) simulation.Stop();

        simulation.Update(); 
        simulation.GatherData();
    }

    if(rank == 0) CloseWindow();
    
    MPI_Finalize();
    return 0;
}