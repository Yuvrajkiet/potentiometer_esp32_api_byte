#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// WiFi credentials
#define WIFI_SSID "Wokwi-GUEST"
#define WIFI_PASS ""

// Pin definitions
#define POT_PIN A0
#define GET_BTN_PIN 12
#define POST_BTN_PIN 13
#define TOGGLE_BTN_PIN 14
#define GREEN_LED_PIN 25
#define RED_LED_PIN 26

// OLED display settings
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// API endpoints
const char *GET_URL = "https://task2025.swymbnsl.com/api/get-key";
const char *POST_URL = "https://task2025.swymbnsl.com/api/post-key";

// Global variables
String username = "";
String password = "";
bool isUsernameField = true; // true = username, false = password
int lastPotValue = 0;
bool lastGetBtnState = HIGH;
bool lastPostBtnState = HIGH;
bool lastToggleBtnState = HIGH;
unsigned long lastDebounceTime = 0;
unsigned long debounceDelay = 50;
bool credentialsReceived = false;

// Function declarations
void initWiFi();
void displayMessage(String message);
void handleButtons();
void handlePotentiometer();
void updateInputDisplay();
void performGetRequest();
void performPostRequest();

void setup()
{
    Serial.begin(115200);

    // Initialize pins
    pinMode(GET_BTN_PIN, INPUT_PULLUP);
    pinMode(POST_BTN_PIN, INPUT_PULLUP);
    pinMode(TOGGLE_BTN_PIN, INPUT_PULLUP);
    pinMode(GREEN_LED_PIN, OUTPUT);
    pinMode(RED_LED_PIN, OUTPUT);

    // Turn off LEDs initially
    digitalWrite(GREEN_LED_PIN, LOW);
    digitalWrite(RED_LED_PIN, LOW);

    // Initialize OLED
    if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C))
    {
        Serial.println(F("SSD1306 allocation failed"));
        for (;;)
            ;
    }
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(WHITE);
    display.setCursor(0, 0);
    display.println("Initializing...");
    display.display();

    // Initialize WiFi
    initWiFi();

    // Display ready message
    displayMessage("System Ready\nPress GET to fetch\ncredentials");
}

void initWiFi()
{
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASS);

    Serial.print("Connecting to WiFi");
    display.clearDisplay();
    display.setCursor(0, 0);
    display.println("Connecting WiFi...");
    display.display();

    while (WiFi.status() != WL_CONNECTED)
    {
        Serial.print(".");
        delay(1000);
    }

    Serial.println("\nConnected to WiFi");
    Serial.print("IP address: ");
    Serial.println(WiFi.localIP());

    display.clearDisplay();
    display.setCursor(0, 0);
    display.println("WiFi Connected!");
    display.print("IP: ");
    display.println(WiFi.localIP());
    display.display();
    delay(2000);
}

void loop()
{
    // Handle button presses with debouncing
    handleButtons();

    // Handle potentiometer input for username/password only if credentials received
    if (credentialsReceived)
    {
        handlePotentiometer();
    }

    delay(10);
}

void handleButtons()
{
    bool currentGetBtn = digitalRead(GET_BTN_PIN);
    bool currentPostBtn = digitalRead(POST_BTN_PIN);
    bool currentToggleBtn = digitalRead(TOGGLE_BTN_PIN);

    // GET button pressed
    if (lastGetBtnState == HIGH && currentGetBtn == LOW)
    {
        delay(debounceDelay);
        if (digitalRead(GET_BTN_PIN) == LOW)
        {
            Serial.println("GET button pressed");
            performGetRequest();
        }
    }

    // POST button pressed (only if credentials received)
    if (lastPostBtnState == HIGH && currentPostBtn == LOW && credentialsReceived)
    {
        delay(debounceDelay);
        if (digitalRead(POST_BTN_PIN) == LOW)
        {
            Serial.println("POST button pressed");
            performPostRequest();
        }
    }

    // Toggle button pressed (only if credentials received)
    if (lastToggleBtnState == HIGH && currentToggleBtn == LOW && credentialsReceived)
    {
        delay(debounceDelay);
        if (digitalRead(TOGGLE_BTN_PIN) == LOW)
        {
            Serial.println("Toggle button pressed");
            isUsernameField = !isUsernameField;
            updateInputDisplay();
        }
    }

    lastGetBtnState = currentGetBtn;
    lastPostBtnState = currentPostBtn;
    lastToggleBtnState = currentToggleBtn;
}

void handlePotentiometer()
{
    int potValue = analogRead(POT_PIN);

    // Map potentiometer value to character range (A-Z, a-z, 0-9)
    // Total 62 characters: A-Z(26) + a-z(26) + 0-9(10)
    int mappedValue = map(potValue, 0, 4095, 0, 61);

    // Convert to character
    char newChar;
    if (mappedValue < 26)
    {
        newChar = 'A' + mappedValue; // A-Z
    }
    else if (mappedValue < 52)
    {
        newChar = 'a' + (mappedValue - 26); // a-z
    }
    else
    {
        newChar = '0' + (mappedValue - 52); // 0-9
    }

    // Update display only if value changed
    if (mappedValue != lastPotValue)
    {
        lastPotValue = mappedValue;

        // Update current field with new character (simple single character for demo)
        if (isUsernameField)
        {
            username = String(newChar);
        }
        else
        {
            password = String(newChar);
        }

        updateInputDisplay();
    }
}

void updateInputDisplay()
{
    display.clearDisplay();
    display.setCursor(0, 0);
    display.println("Modify Credentials:");
    display.println();

    if (isUsernameField)
    {
        display.println("> Username: " + username);
        display.println("  Password: " + password);
    }
    else
    {
        display.println("  Username: " + username);
        display.println("> Password: " + password);
    }

    display.println();
    display.println("Pot: Change char");
    display.println("Toggle: Switch field");
    display.println("POST: Send modified");

    display.display();
}

void performGetRequest()
{
    displayMessage("Fetching credentials\nfrom server...");

    // Turn off LEDs first
    digitalWrite(GREEN_LED_PIN, LOW);
    digitalWrite(RED_LED_PIN, LOW);

    if (WiFi.status() != WL_CONNECTED)
    {
        displayMessage("WiFi not connected!");
        digitalWrite(RED_LED_PIN, HIGH);
        return;
    }

    bool success = false;
    int retries = 0;
    const int MAX_RETRIES = 10;   // retry up to 10 times
    const int RETRY_DELAY = 2000; // wait 2 seconds between retries

    while (!success && retries < MAX_RETRIES)
    {
        WiFiClientSecure client;
        client.setInsecure();

        HTTPClient http;
        http.begin(client, GET_URL);
        http.addHeader("Content-Type", "application/json");

        int httpResponseCode = http.GET();
        Serial.println("Attempt #" + String(retries + 1));

        if (httpResponseCode > 0)
        {
            String response = http.getString();
            Serial.println("GET Response Code: " + String(httpResponseCode));
            Serial.println("GET Response: " + response);

            if (httpResponseCode == 200)
            {
                JsonDocument doc;
                DeserializationError error = deserializeJson(doc, response);

                if (!error && doc["success"] == true &&
                    doc.containsKey("username") && doc.containsKey("password"))
                {
                    username = doc["username"].as<String>();
                    password = doc["password"].as<String>();
                    credentialsReceived = true;

                    display.clearDisplay();
                    display.setCursor(0, 0);
                    display.println("Credentials received:");
                    display.println("Username: " + username);
                    display.println("Password: " + password);
                    display.println();
                    display.println("Modify and POST");
                    display.display();

                    digitalWrite(GREEN_LED_PIN, HIGH);
                    success = true; // exit loop
                }
                else
                {
                    Serial.println("Invalid JSON or success:false");
                }
            }
            else
            {
                Serial.println("Non-200 HTTP code");
            }
        }
        else
        {
            Serial.println("GET Failed, code: " + String(httpResponseCode));
        }

        http.end();

        if (!success)
        {
            retries++;
            if (retries < MAX_RETRIES)
            {
                displayMessage("Retrying... (" + String(retries) + ")");
                delay(RETRY_DELAY);
            }
        }
    }

    if (!success)
    {
        displayMessage("GET Failed after\n" + String(MAX_RETRIES) + " attempts");
        digitalWrite(RED_LED_PIN, HIGH);
    }
}

void performPostRequest()
{
    displayMessage("Sending modified\ncredentials...");

    // Turn off both LEDs first
    digitalWrite(GREEN_LED_PIN, LOW);
    digitalWrite(RED_LED_PIN, LOW);

    if (WiFi.status() == WL_CONNECTED && username != "" && password != "")
    {
        WiFiClientSecure client;
        client.setInsecure(); // Skip certificate validation for simplicity

        HTTPClient http;
        http.begin(client, POST_URL);
        http.addHeader("Content-Type", "application/json");

        // Create JSON payload
        JsonDocument doc;
        doc["username"] = username;
        doc["password"] = password;

        String jsonString;
        serializeJson(doc, jsonString);

        Serial.println("Sending JSON: " + jsonString);

        int httpResponseCode = http.POST(jsonString);

        if (httpResponseCode > 0)
        {
            String response = http.getString();
            Serial.println("POST Response Code: " + String(httpResponseCode));
            Serial.println("POST Response: " + response);

            if (httpResponseCode == 200 || httpResponseCode == 201)
            {
                // Success - Turn on Green LED
                digitalWrite(GREEN_LED_PIN, HIGH);
                displayMessage("POST Success!\nGreen LED ON\n\nCredentials sent\nsuccessfully!");
            }
            else
            {
                // Failed - Turn on Red LED
                digitalWrite(RED_LED_PIN, HIGH);
                displayMessage("POST Failed!\nRed LED ON\n\nCode: " + String(httpResponseCode) + "\n" + response);
            }
        }
        else
        {
            // Failed - Turn on Red LED
            digitalWrite(RED_LED_PIN, HIGH);
            displayMessage("POST Failed!\nConnection Error\n\nCode: " + String(httpResponseCode));
        }

        http.end();
    }
    else
    {
        digitalWrite(RED_LED_PIN, HIGH);
        displayMessage("POST Failed!\nNo credentials or\nWiFi issue!");
    }
}

void displayMessage(String message)
{
    display.clearDisplay();
    display.setCursor(0, 0);
    display.println(message);
    display.display();
    Serial.println(message);
}