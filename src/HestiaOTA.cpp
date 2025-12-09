#include <Arduino.h>
#include <WebServer.h>
#include <WiFi.h>
#include <Update.h>

#include "HestiaConfig.h"    // pour getParam()
#include "HardwareInit.h"    // pour watchdogKick
#include "HestiaOTA.h"   // header minimal fourni plus tard si nécessaire

// ---------------------------------------------------------------------------
// INTERNAL STATE
// ---------------------------------------------------------------------------
static WebServer server(80);
static int loginAttempts = 0;
static const int MAX_ATTEMPTS = 5;

// ---------------------------------------------------------------------------
// HELPERS
// ---------------------------------------------------------------------------

static String makeTitle()
{
    String dev = HestiaConfig::getParam("device_id");
    String ver = HestiaConfig::getParam("version_prog");
    return dev + " - " + ver;
}

static void rebootDevice()
{
    server.send(200, "text/html",
        "<html><body><h2>Rebooting...</h2></body></html>");
    delay(1500);
    ESP.restart();
}

// ---------------------------------------------------------------------------
// LOGIN PAGE (if user/pass configured)
// ---------------------------------------------------------------------------

static void handleLoginPage(bool invalid = false)
{
    String html;
    html += "<html><body>";
    html += "<h2>" + makeTitle() + "</h2>";

    if (invalid)
        html += "<p style='color:red;'>Invalid login or password</p>";

    html += "<form method='POST' action='/login'>";
    html += "Login:<br><input name='user'><br><br>";
    html += "Password:<br><input name='pass' type='password'><br><br>";
    html += "<button type='submit'>Login</button>";
    html += "</form><br>";

    html += "<form method='POST' action='/cancel'>";
    html += "<button type='submit'>Cancel</button>";
    html += "</form>";

    html += "</body></html>";

    server.send(200, "text/html", html);
}

static void handleLoginPost()
{
    if (loginAttempts >= MAX_ATTEMPTS)
    {
        rebootDevice();
        return;
    }

    String u = server.arg("user");
    String p = server.arg("pass");

    String cu = HestiaConfig::getParam("iot_user");
    String cp = HestiaConfig::getParam("iot_pass");

    if (u == cu && p == cp)
    {
        // LOGIN OK → go to OTA main page
        loginAttempts = 0;
        server.sendHeader("Location", "/ota");
        server.send(302);
        return;
    }

    loginAttempts++;
    handleLoginPage(true);
}

// ---------------------------------------------------------------------------
// OTA FILE SELECTION PAGE
// ---------------------------------------------------------------------------

static void handleOtaPage()
{
    String html;
    html += "<html><body>";
    html += "<h2>" + makeTitle() + "</h2>";

    html += "<form method='POST' action='/upload' enctype='multipart/form-data'>";
    html += "<input type='file' name='firmware'><br><br>";
    html += "<button type='submit'>Update</button>";
    html += "</form><br>";

    html += "<form method='POST' action='/cancel'>";
    html += "<button type='submit'>Cancel</button>";
    html += "</form>";

    html += "</body></html>";

    server.send(200, "text/html", html);
}

// ---------------------------------------------------------------------------
// HANDLE UPLOAD STREAMING
// ---------------------------------------------------------------------------

static void handleUpload()
{
    HTTPUpload& up = server.upload();

    if (up.status == UPLOAD_FILE_START)
    {
        loginAttempts = 0;
        Update.begin();   // no size limit specified, allows auto-detection
    }
    else if (up.status == UPLOAD_FILE_WRITE)
    {
        Update.write(up.buf, up.currentSize);
    }
    else if (up.status == UPLOAD_FILE_END)
    {
        if (Update.end(true))
        {
            server.send(200, "text/html",
                "<html><body><h2>Firmware updated successfully. Rebooting…</h2></body></html>");
            delay(1500);
            ESP.restart();
        }
        else
        {
            server.send(500, "text/html",
                "<html><body><h2>Update failed.</h2></body></html>");
        }
    }
}

// ---------------------------------------------------------------------------
// CANCEL → reboot
// ---------------------------------------------------------------------------

static void handleCancel()
{
    rebootDevice();
}

// ---------------------------------------------------------------------------
// ROUTER
// ---------------------------------------------------------------------------

static void configureRoutes()
{
    server.on("/", []() {
        String u = HestiaConfig::getParam("iot_user");
        String p = HestiaConfig::getParam("iot_pass");

        if (u == "" && p == "")
            handleOtaPage();
        else
            handleLoginPage(false);
    });

    server.on("/login", HTTP_POST, handleLoginPost);
    server.on("/ota", HTTP_GET, handleOtaPage);
    server.on("/cancel", HTTP_POST, handleCancel);

    server.on(
        "/upload",
        HTTP_POST,
        []() {},   // finished by handler
        handleUpload
    );

    server.onNotFound([]() {
        server.send(404, "text/plain", "Not found");
    });
}

// ---------------------------------------------------------------------------
// PUBLIC ENTRYPOINT
// ---------------------------------------------------------------------------

void HestiaOTA_Web_Start()
{
    loginAttempts = 0;

    configureRoutes();
    server.begin();

    // BLOCKING LOOP (as per your specification)
    while (true)
    {
        server.handleClient();
        HardwareInit::watchdogKick();
        delay(2);
    }
}
