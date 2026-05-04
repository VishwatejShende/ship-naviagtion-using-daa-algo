#include "command.h"
#include "simulation.h"

class AddObstacleCommand : public Command {
public:
    AddObstacleCommand(Simulation* sim, Obstacle obs) : simulation(sim), obstacle(obs) {}
    void execute() override {
        simulation->addObstacle(obstacle);
    }
    void undo() override {
        // In a real app, you'd need a way to remove the specific obstacle
    }
private:
    Simulation* simulation;
    Obstacle obstacle;
};
