#include "cREST.h"
#include "DeviceController.h"
#include "FirewallController.h"
#include "NetworkController.h"
#include "StatusController.h"
#include "SystemController.h"
#include "UserController.h"
#include "WifiController.h"

static void PrintEnv(char **envp) {
    for (; *envp != NULL; envp++) {
        DEBUG_PRINT("%s", *envp);
    }
}

Controller deviceController;
Controller firewallController;
Controller networkController;
Controller statusController;
Controller systemController;
Controller userController;
Controller wifiController;

// Register controllers (NULL terminated)
Controller *controller = NULL;
Controller *controllers[] = {
    &deviceController,
    &firewallController,
    &networkController,
    &statusController,
    &systemController,
    &userController,
    &wifiController,
    NULL};

// Method Not Allowed Page
const char *methodNotAllowedPage =
    "<!DOCTYPE html>\n"
    "<html lang=\"en\">\n"
    "<head>\n"
    "    <meta charset=\"UTF-8\">\n"
    "    <meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0\">\n"
    "    <title>Method Not Allowed</title>\n"
    "    <style>\n"
    "        body {\n"
    "            font-family: Arial, sans-serif;\n"
    "            text-align: center;\n"
    "            padding: 50px;\n"
    "        }\n"
    "        h1 {\n"
    "            color: #dc3545;\n"
    "        }\n"
    "        p {\n"
    "            color: #343a40;\n"
    "        }\n"
    "    </style>\n"
    "</head>\n"
    "<body>\n"
    "    <h1>405 - Method Not Allowed</h1>\n"
    "    <p>The requested method is not supported for this resource.</p>\n"
    "</body>\n"
    "</html>\n";

void initControllers() {
    // Initialize DeviceController
    cREST_init_controller(&deviceController, "/device", deviceGetHandler, devicePutHandler, devicePostHandler, deviceDeleteHandler, devicePatchHandler);

    // Initialize FirewallController
    cREST_init_controller(&firewallController, "/firewall", firewallGetHandler, firewallPutHandler, firewallPostHandler, firewallDeleteHandler, firewallPatchHandler);

    // Initialize NetworkController
    cREST_init_controller(&networkController, "/network", networkGetHandler, networkPutHandler, networkPostHandler, networkDeleteHandler, networkPatchHandler);

    // Initialize StatusController
    cREST_init_controller(&statusController, "/status", statusGetHandler, statusPutHandler, statusPostHandler, statusDeleteHandler, statusPatchHandler);

    // Initialize SystemController
    cREST_init_controller(&systemController, "/system", systemGetHandler, systemPutHandler, systemPostHandler, systemDeleteHandler, systemPatchHandler);

    // Initialize UserController
    cREST_init_controller(&userController, "/user", userGetHandler, userPutHandler, userPostHandler, userDeleteHandler, userPatchHandler);

    // Initialize WifiController
    cREST_init_controller(&wifiController, "/wifi", wifiGetHandler, wifiPutHandler, wifiPostHandler, wifiDeleteHandler, wifiPatchHandler);
}

void main(int argc, char *argv[], char *env[]) {

    FCGX_Stream *in, *out, *err;
    FCGX_ParamArray envp;

    (void)argc;
    (void)argv;
    (void)env;

    initControllers();

    Response *response = NULL;

    // FCGX_Init() initializes the FastCGI library. It must be called before any other FastCGI functions are used.
    FCGX_Init();

    DEBUG_PRINT("After FCGX_Init()");

    // Prepare the FastCGI request structure. This function initializes the FCGX_Request structure, which is used to handle incoming FastCGI requests.
    while (FCGX_Accept(&in, &out, &err, &envp) >= 0) {
        DEBUG_PRINT("Enter FCGX_Accept loop");

        PrintEnv(envp);

        // Pass the request to the cREST dispatcher, which reads PATH_INFO/REQUEST_METHOD/QUERY_STRING
        // plus (for POST/PUT/PATCH) the request body straight out of envp/in, then routes it to the
        // matching controller handler.
        controller = cREST_dispatch(in, envp, controllers);

        if (controller) {
            // If a matching controller is found, call the appropriate handler function (e.g., statusGetHandler) to process the request and generate a response.
            response = &(controller->response);
            FCGX_FPrintF(out, "Status: %d OK\r\n", response->code);
            FCGX_FPrintF(out, "Content-type: %s\r\n\r\n", response->type);
            FCGX_FPrintF(out, "%s\r\n", response->content);
        } else {
            // Handle other HTTP methods if needed
            FCGX_FPrintF(out, "Status: %d Method Not Allowed\r\n", 405);
            FCGX_FPrintF(out, "Content-type: %s\r\n\r\n", "text/html");
            FCGX_FPrintF(out, "%s\r\n", methodNotAllowedPage);
        }
    }
}
