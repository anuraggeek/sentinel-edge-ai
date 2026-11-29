// Minimal Telegram Bot API client (sendMessage, sendPhoto) over HTTPS.
#pragma once
#include <Arduino.h>
#include <WiFiClientSecure.h>

namespace telegram {

inline bool enabled(const char *token, const char *chat)
{
    return token[0] != '\0' && chat[0] != '\0';
}

// Note: setInsecure() skips certificate checks to keep the sketch small. For a
// production device, pin api.telegram.org's root certificate with setCACert().
inline bool sendMessage(const char *token, const char *chat, const String &text)
{
    if (!enabled(token, chat)) {
        return false;
    }
    WiFiClientSecure client;
    client.setInsecure();
    if (!client.connect("api.telegram.org", 443)) {
        return false;
    }
    String body = String("{\"chat_id\":\"") + chat + "\",\"text\":\"" + text + "\"}";
    client.print(String("POST /bot") + token + "/sendMessage HTTP/1.1\r\n"
                 + "Host: api.telegram.org\r\nContent-Type: application/json\r\n"
                 + "Content-Length: " + body.length() + "\r\nConnection: close\r\n\r\n" + body);
    const bool ok = client.find("\"ok\":true");
    client.stop();
    return ok;
}

inline bool sendPhoto(const char *token, const char *chat, const uint8_t *jpg, size_t len,
                      const String &caption)
{
    if (!enabled(token, chat)) {
        return false;
    }
    WiFiClientSecure client;
    client.setInsecure();
    if (!client.connect("api.telegram.org", 443)) {
        return false;
    }
    const String boundary = "SentinelBoundary7MA4YWxk";
    const String head = "--" + boundary + "\r\nContent-Disposition: form-data; name=\"chat_id\"\r\n\r\n"
        + chat + "\r\n--" + boundary
        + "\r\nContent-Disposition: form-data; name=\"caption\"\r\n\r\n" + caption + "\r\n--"
        + boundary
        + "\r\nContent-Disposition: form-data; name=\"photo\"; filename=\"sentinel.jpg\"\r\n"
          "Content-Type: image/jpeg\r\n\r\n";
    const String tail = "\r\n--" + boundary + "--\r\n";
    client.print(String("POST /bot") + token + "/sendPhoto HTTP/1.1\r\nHost: api.telegram.org\r\n"
                 + "Content-Type: multipart/form-data; boundary=" + boundary + "\r\n"
                 + "Content-Length: " + (head.length() + len + tail.length())
                 + "\r\nConnection: close\r\n\r\n");
    client.print(head);
    for (size_t i = 0; i < len; i += 1024) {
        client.write(jpg + i, min((size_t)1024, len - i));
    }
    client.print(tail);
    const bool ok = client.find("\"ok\":true");
    client.stop();
    return ok;
}

} // namespace telegram
