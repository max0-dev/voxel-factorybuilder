#include "Logging/DevLog.h"
#include "DevApp.h"

int main() {
    Log::Info("Starting dev");
    VoxfabDev::DevApp app;
    app.Run();
}
