#include "Logging/DevLog.h"
#include "voxfab/App/App.h"

int main() {
    VoxfabDev::Log::Info("Starting dev");

    VoxfabCore::App app;
    app.Run();
}
