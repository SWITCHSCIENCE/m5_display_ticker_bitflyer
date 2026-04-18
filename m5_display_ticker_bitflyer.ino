#include <ArduinoJson.h>
#include <ArduinoWebsockets.h>
#include <Preferences.h>
#include <WiFiProv.h>
#include <WiFi.h>
#include <M5Unified.h>

using namespace websockets;

Preferences pref;
WebsocketsClient client;
DynamicJsonDocument doc(1024);
M5Canvas canvas(&M5.Display);
M5Canvas canvas2(&M5.Display);

const char *wss_endpoint = "wss://ws.lightstream.bitflyer.com/json-rpc";
const char wss_ca_cert[] =
    "-----BEGIN CERTIFICATE-----\n"
    "MIIDxTCCAq2gAwIBAgIBADANBgkqhkiG9w0BAQsFADCBgzELMAkGA1UEBhMCVVMx\n"
    "EDAOBgNVBAgTB0FyaXpvbmExEzARBgNVBAcTClNjb3R0c2RhbGUxGjAYBgNVBAoT\n"
    "EUdvRGFkZHkuY29tLCBJbmMuMTEwLwYDVQQDEyhHbyBEYWRkeSBSb290IENlcnRp\n"
    "ZmljYXRlIEF1dGhvcml0eSAtIEcyMB4XDTA5MDkwMTAwMDAwMFoXDTM3MTIzMTIz\n"
    "NTk1OVowgYMxCzAJBgNVBAYTAlVTMRAwDgYDVQQIEwdBcml6b25hMRMwEQYDVQQH\n"
    "EwpTY290dHNkYWxlMRowGAYDVQQKExFHb0RhZGR5LmNvbSwgSW5jLjExMC8GA1UE\n"
    "AxMoR28gRGFkZHkgUm9vdCBDZXJ0aWZpY2F0ZSBBdXRob3JpdHkgLSBHMjCCASIw\n"
    "DQYJKoZIhvcNAQEBBQADggEPADCCAQoCggEBAL9xYgjx+lk09xvJGKP3gElY6SKD\n"
    "E6bFIEMBO4Tx5oVJnyfq9oQbTqC023CYxzIBsQU+B07u9PpPL1kwIuerGVZr4oAH\n"
    "/PMWdYA5UXvl+TW2dE6pjYIT5LY/qQOD+qK+ihVqf94Lw7YZFAXK6sOoBJQ7Rnwy\n"
    "DfMAZiLIjWltNowRGLfTshxgtDj6AozO091GB94KPutdfMh8+7ArU6SSYmlRJQVh\n"
    "GkSBjCypQ5Yj36w6gZoOKcUcqeldHraenjAKOc7xiID7S13MMuyFYkMlNAJWJwGR\n"
    "tDtwKj9useiciAF9n9T521NtYJ2/LOdYq7hfRvzOxBsDPAnrSTFcaUaz4EcCAwEA\n"
    "AaNCMEAwDwYDVR0TAQH/BAUwAwEB/zAOBgNVHQ8BAf8EBAMCAQYwHQYDVR0OBBYE\n"
    "FDqahQcQZyi27/a9BUFuIMGU2g/eMA0GCSqGSIb3DQEBCwUAA4IBAQCZ21151fmX\n"
    "WWcDYfF+OwYxdS2hII5PZYe096acvNjpL9DbWu7PdIxztDhC2gV7+AJ1uP2lsdeu\n"
    "9tfeE8tTEH6KRtGX+rcuKxGrkLAngPnon1rpN5+r5N9ss4UXnT3ZJE95kTXWXwTr\n"
    "gIOrmgIttRD02JDHBHNA7XIloKmf7J6raBKZV8aPEjoJpL1E/QYVN8Gb5DKj7Tjo\n"
    "2GTzLH4U/ALqn83/B2gX2yKQOC16jdFU8WnjXzPKej17CuPKf1855eJ1usV2GDPO\n"
    "LPAvTK33sefOT6jEm0pUBsV/fdUID+Ic/n4XuKxe9tQWskMJDE32p2u0mYRlynqI\n"
    "4uJEvlz36hz1\n"
    "-----END CERTIFICATE-----\n";

// Replace these placeholders with your actual Wi-Fi credentials.
const char *wifi_ssid = "SSID";
const char *wifi_password = "PASSWORD";

int ticker_style;
int brightness;
hw_timer_t *timer = nullptr;

#define MAKE_COLOR(r, g, b) (((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3))
#define BACKGROUND MAKE_COLOR(27, 31, 39)
#define BORDER_COLOR WHITE
#define NORMAL_TEXT_COLOR WHITE
#define BID_TEXT_COLOR MAKE_COLOR(255, 192, 44)
#define ASK_TEXT_COLOR MAKE_COLOR(255, 108, 79)

#define REG_FONT fonts::lgfxJapanGothic_20
#define REG_SPACEWIDTH 14

#define BOLD_FONT fonts::lgfxJapanGothic_20
#define BOLD_SPACEWIDTH 13

#define LARGE_FONT fonts::lgfxJapanGothic_32
#define LARGE_SPACEWIDTH 19
#define LARGE_HIGH 35

#define ROW_H 26
#define BASE_OFS 3

#define VOL24_X (320 - REG_SPACEWIDTH * 11)
#define VOL24_Y (ROW_H * 0)
#define ASK_X 0
#define ASK_Y (ROW_H * 1)
#define LTP_X (REG_SPACEWIDTH * 7)
#define LTP_Y (ROW_H * 2)
#define BID_X (REG_SPACEWIDTH * 7)
#define BID_Y (ROW_H * 3)

#define DEFAULT_STYLE 0
#define DEFAULT_BRIGHTNESS 1

static const uint8_t BRIGHTNESS_LEVELS[] = {
    80,
    120,
    160,
    200,
    255,
};
#define BRIGHTNESS_MAX (sizeof(BRIGHTNESS_LEVELS) / sizeof(BRIGHTNESS_LEVELS[0]))

void drawTicker(JsonObject ticker, int ofx, int ofy);
void drawTicker2(JsonObject ticker, long diff, int ofx, int ofy);
void drawDisparity(float disparity, int ofx, int ofy);
void drawProvMsg(const char *msg1, const char *msg2);
void configureCanvasFonts();
void initTickerCanvases();
void clearTickerRows();
void drawStaticLayout();
void drawWifiStatus(const char *message);
bool connectWifi();
void connectWebsocket();
void toggleTickerStyle();
void setBrightness(int bright);

void ARDUINO_ISR_ATTR resetModule()
{
    esp_restart();
}

template <typename TDisplay>
void setRegularFont(TDisplay &display)
{
    display.setFont(&REG_FONT);
    display.setTextSize(1);
}

template <typename TDisplay>
void setBoldFont(TDisplay &display)
{
    display.setFont(&BOLD_FONT);
    display.setTextSize(1);
}

template <typename TDisplay>
void setLargeFont(TDisplay &display)
{
    display.setFont(&LARGE_FONT);
    display.setTextSize(1);
}

void configureCanvasFonts()
{
    canvas.setColorDepth(16);
    setRegularFont(canvas);

    canvas2.setColorDepth(16);
    setLargeFont(canvas2);
}

void initTickerCanvases()
{
    canvas.deleteSprite();
    canvas2.deleteSprite();

    if (ticker_style == 0)
    {
        canvas.createSprite(REG_SPACEWIDTH * 11, ROW_H);
        canvas2.createSprite(LARGE_SPACEWIDTH * 8, LARGE_HIGH);
    }
    else
    {
        canvas.createSprite(REG_SPACEWIDTH * 15, ROW_H);
    }

    configureCanvasFonts();
}

void clearTickerRows()
{
    M5.Display.fillRect(0, ROW_H * 1, 320, ROW_H * 3, BACKGROUND);
    M5.Display.fillRect(0, ROW_H * 5, 320, ROW_H * 3, BACKGROUND);
}

void drawStaticLayout()
{
    M5.Display.fillScreen(BACKGROUND);
    M5.Display.setTextColor(WHITE, BACKGROUND);

    setBoldFont(M5.Display);
    M5.Display.setCursor(0, BASE_OFS);
    M5.Display.print("BTC-FX/JPY");
    M5.Display.drawLine(0, ROW_H - 1, M5.Display.width(), ROW_H - 1, BORDER_COLOR);

    M5.Display.setCursor(0, BASE_OFS + ROW_H * 4);
    M5.Display.print("BTC/JPY");
    M5.Display.drawLine(0, ROW_H * 5 - 1, M5.Display.width(), ROW_H * 5 - 1, BORDER_COLOR);

    setRegularFont(M5.Display);
    M5.Display.setCursor(0, BASE_OFS + ROW_H * 8);
    M5.Display.print("Disparity:");
}

void drawWifiStatus(const char *message)
{
    const int x = REG_SPACEWIDTH * 10;
    const int y = ROW_H * 8;
    setRegularFont(M5.Display);
    M5.Display.setTextColor(WHITE, BACKGROUND);
    M5.Display.fillRect(x, y, M5.Display.width() - x, ROW_H, BACKGROUND);
    M5.Display.drawString(message, x, y + BASE_OFS);
}

bool connectWifi()
{
    WiFi.mode(WIFI_STA);
    WiFi.begin(wifi_ssid, wifi_password);

    drawWifiStatus("WiFi connecting...");
    Serial.printf("Connecting to WiFi SSID: %s\n", wifi_ssid);

    for (int i = 0; i < 20; ++i)
    {
        if (WiFi.status() == WL_CONNECTED)
        {
            drawWifiStatus("WiFi connected");
            Serial.println("WiFi connected");
            Serial.println(WiFi.localIP());
            return true;
        }

        delay(500);
    }

    drawWifiStatus("WiFi connect failed");
    Serial.println("WiFi connection failed");
    return false;
}

void connectWebsocket()
{
    Serial.print("Websocket connecting...");
    drawWifiStatus("WebSocket connecting...");

    if (client.connect(wss_endpoint))
    {
        Serial.println("Done!");
        drawWifiStatus("WebSocket connected");
        client.ping();
    }
    else
    {
        Serial.println("Not Connected!");
        drawWifiStatus("WebSocket retrying...");
        delay(5000);
    }
}

void toggleTickerStyle()
{
    ticker_style = (ticker_style == 0) ? 1 : 0;
    pref.putUShort("style", ticker_style);
    clearTickerRows();
    initTickerCanvases();
}

void onMessageCallback(WebsocketsMessage message)
{
    timerWrite(timer, 0);

    DeserializationError error = deserializeJson(doc, message.data());
    if (error)
    {
        Serial.print("deserializeJson() failed: ");
        Serial.println(error.f_str());
        return;
    }

    const char *params_channel = doc["params"]["channel"];
    JsonObject params_message = doc["params"]["message"];
    static long fx_btc_jpy_ltp = 0;
    static long btc_jpy_ltp = 0;

    if (params_channel == nullptr || params_message.isNull())
    {
        return;
    }

    if (strncmp(params_channel, "lightning_ticker_FX_BTC_JPY", sizeof("lightning_ticker_FX_BTC_JPY")) == 0)
    {
        long ltp = long(params_message["ltp"]);
        if (ticker_style == 0)
        {
            drawTicker2(params_message, ltp - fx_btc_jpy_ltp, 0, ROW_H * 0);
        }
        else
        {
            drawTicker(params_message, 0, ROW_H * 0);
        }
        fx_btc_jpy_ltp = ltp;
    }
    else if (strncmp(params_channel, "lightning_ticker_BTC_JPY", sizeof("lightning_ticker_BTC_JPY")) == 0)
    {
        long ltp = long(params_message["ltp"]);
        if (ticker_style == 0)
        {
            drawTicker2(params_message, ltp - btc_jpy_ltp, 0, ROW_H * 4);
        }
        else
        {
            drawTicker(params_message, 0, ROW_H * 4);
        }
        btc_jpy_ltp = ltp;
    }

    if (btc_jpy_ltp > 0 && fx_btc_jpy_ltp > 0)
    {
        float disparity = ((float)fx_btc_jpy_ltp / (float)btc_jpy_ltp - 1.0f) * 100.0f;
        drawDisparity(disparity, REG_SPACEWIDTH * 10, ROW_H * 8);
    }
}

void onEventsCallback(WebsocketsEvent event, String data)
{
    (void)data;

    if (event == WebsocketsEvent::ConnectionOpened)
    {
        Serial.println("Connection Opened");
        client.send("{\"method\":\"subscribe\",\"params\":{\"channel\":\"lightning_ticker_FX_BTC_JPY\"}}");
        client.send("{\"method\":\"subscribe\",\"params\":{\"channel\":\"lightning_ticker_BTC_JPY\"}}");
    }
    else if (event == WebsocketsEvent::ConnectionClosed)
    {
        Serial.println("Connection Closed");
        drawWifiStatus("WebSocket closed");
    }
    else if (event == WebsocketsEvent::GotPing)
    {
        client.pong();
    }
}

void drawTicker(JsonObject ticker, int ofx, int ofy)
{
    long ltp = long(ticker["ltp"]);
    long best_ask = long(ticker["best_ask"]);
    long best_bid = long(ticker["best_bid"]);
    long spread = best_ask - best_bid;
    float best_ask_size = float(ticker["best_ask_size"]);
    float best_bid_size = float(ticker["best_bid_size"]);
    float volume = float(ticker["volume"]);

    canvas.fillSprite(BACKGROUND);
    canvas.drawLine(0, ROW_H - 1, canvas.width(), ROW_H - 1, BORDER_COLOR);
    canvas.setTextColor(NORMAL_TEXT_COLOR, BACKGROUND);
    canvas.setCursor(0, BASE_OFS);
    canvas.printf("%8dBTC", long(volume));
    canvas.pushSprite(VOL24_X + ofx, VOL24_Y + ofy);

    canvas.fillSprite(BACKGROUND);
    canvas.setTextColor(ASK_TEXT_COLOR, BACKGROUND);
    canvas.setCursor(0, BASE_OFS);
    canvas.printf("%7.3f%8d", best_ask_size, best_ask);
    canvas.pushSprite(ASK_X + ofx, ASK_Y + ofy);

    canvas.fillSprite(BACKGROUND);
    canvas.setTextColor(NORMAL_TEXT_COLOR, BACKGROUND);
    canvas.setCursor(0, BASE_OFS);
    canvas.printf("%8d%7d", ltp, spread);
    canvas.pushSprite(LTP_X + ofx, LTP_Y + ofy);

    canvas.fillSprite(BACKGROUND);
    canvas.setTextColor(BID_TEXT_COLOR, BACKGROUND);
    canvas.setCursor(0, BASE_OFS);
    canvas.printf("%8d%7.3f", best_bid, best_bid_size);
    canvas.pushSprite(BID_X + ofx, BID_Y + ofy);
}

void drawTicker2(JsonObject ticker, long diff, int ofx, int ofy)
{
    long ltp = long(ticker["ltp"]);
    long best_ask = long(ticker["best_ask"]);
    long best_bid = long(ticker["best_bid"]);
    long spread = best_ask - best_bid;
    float volume = float(ticker["volume"]);

    canvas.fillSprite(BACKGROUND);
    canvas.drawLine(0, ROW_H - 1, canvas.width(), ROW_H - 1, BORDER_COLOR);
    canvas.setTextColor(NORMAL_TEXT_COLOR, BACKGROUND);
    canvas.setCursor(0, BASE_OFS);
    canvas.printf("%8dBTC", long(volume));
    canvas.pushSprite(VOL24_X + ofx, VOL24_Y + ofy);

    canvas.fillSprite(BACKGROUND);
    canvas.setTextColor(ASK_TEXT_COLOR, BACKGROUND);
    canvas.setCursor(0, BASE_OFS);
    canvas.printf("%8d", best_ask);
    canvas.pushSprite(REG_SPACEWIDTH * 14 + ofx, ASK_Y + ofy);

    canvas.fillSprite(BACKGROUND);
    canvas.setTextColor(NORMAL_TEXT_COLOR, BACKGROUND);
    canvas.setCursor(0, BASE_OFS);
    canvas.printf("%8d", spread);
    canvas.pushSprite(REG_SPACEWIDTH * 14 + ofx, LTP_Y + ofy);

    canvas.fillSprite(BACKGROUND);
    canvas.setTextColor(BID_TEXT_COLOR, BACKGROUND);
    canvas.setCursor(0, BASE_OFS);
    canvas.printf("%8d", best_bid);
    canvas.pushSprite(REG_SPACEWIDTH * 14 + ofx, BID_Y + ofy);

    if (diff > 0)
    {
        canvas2.setTextColor(BID_TEXT_COLOR, BACKGROUND);
    }
    else if (diff < 0)
    {
        canvas2.setTextColor(ASK_TEXT_COLOR, BACKGROUND);
    }
    else
    {
        canvas2.setTextColor(NORMAL_TEXT_COLOR, BACKGROUND);
    }

    canvas2.fillSprite(BACKGROUND);
    canvas2.setCursor(0, BASE_OFS);
    canvas2.printf("%8d", ltp);
    canvas2.pushSprite(LARGE_SPACEWIDTH + ofx, LTP_Y - 3 + ofy);
}

void drawDisparity(float disparity, int ofx, int ofy)
{
    canvas.fillSprite(BACKGROUND);
    canvas.setTextColor(NORMAL_TEXT_COLOR, BACKGROUND);
    canvas.setCursor(0, BASE_OFS);
    canvas.printf("%.3f%%", disparity);
    canvas.pushSprite(ofx, ofy);
}

void drawProvMsg(const char *msg1, const char *msg2)
{
    const int y = ROW_H * 7;
    setRegularFont(M5.Display);
    M5.Display.fillRect(0, y, M5.Display.width(), ROW_H * 2, BACKGROUND);
    M5.Display.setTextColor(WHITE, BACKGROUND);
    M5.Display.drawCenterString(msg1, M5.Display.width() / 2, y + BASE_OFS);
    M5.Display.drawCenterString(msg2, M5.Display.width() / 2, y + BASE_OFS + ROW_H);
}

void setBrightness(int bright)
{
    bright = constrain(bright, 0, int(BRIGHTNESS_MAX) - 1);
    M5.Display.setBrightness(BRIGHTNESS_LEVELS[bright]);
}

void setup()
{
    auto cfg = M5.config();
    cfg.serial_baudrate = 115200;
    M5.begin(cfg);

    if (!pref.begin("settings", false))
    {
        Serial.println("Preferences init failed");
    }

    ticker_style = pref.getUShort("style", DEFAULT_STYLE);
    brightness = pref.getUShort("bright", DEFAULT_BRIGHTNESS);
    setBrightness(brightness);

    drawStaticLayout();
    initTickerCanvases();

    client.onMessage(onMessageCallback);
    client.onEvent(onEventsCallback);
    client.setCACert(wss_ca_cert);

    timer = timerBegin(1000000);
    timerAttachInterrupt(timer, &resetModule);
    timerAlarm(timer, 60 * 1000 * 1000, false, 0);

    connectWifi();
}

void loop()
{
    M5.update();

    if (M5.BtnA.wasPressed())
    {
        brightness = max(brightness - 1, 0);
        setBrightness(brightness);
        pref.putUShort("bright", brightness);
    }

    if (M5.BtnC.wasPressed())
    {
        brightness = min(brightness + 1, int(BRIGHTNESS_MAX) - 1);
        setBrightness(brightness);
        pref.putUShort("bright", brightness);
    }

    if (M5.BtnB.wasReleased())
    {
        toggleTickerStyle();
    }

    if (WiFi.status() != WL_CONNECTED)
    {
        connectWifi();
        delay(10);
        return;
    }

    if (client.available())
    {
        client.poll();
    }
    else
    {
        connectWebsocket();
    }

    delay(10);
}
