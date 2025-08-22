#include "deribit_api.h"
#include <iostream>
#include "json.hpp"

using json = nlohmann::json;
using namespace std;


bool DeribitAPI::authenticate() {
    CURL *curl = curl_easy_init();
    if (!curl) {
        cerr << "Failed to initialize CURL." << endl;
        return false;
    }

    string url = base_url + "public/auth";

    json body = {
        {"jsonrpc", "2.0"},
        {"id", 1},
        {"method", "public/auth"},
        {"params", {
            {"grant_type", "client_credentials"},
            {"client_id", client_id},
            {"client_secret", client_secret}
        }}
    };
    string payload = body.dump();

    string response;
    struct curl_slist *headers = nullptr;
    headers = curl_slist_append(headers, "Content-Type: application/json");
    headers = curl_slist_append(headers, "Accept: application/json");

    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_POST, 1L);
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
    curl_easy_setopt(curl, CURLOPT_POSTFIELDS, payload.c_str());
    curl_easy_setopt(curl, CURLOPT_POSTFIELDSIZE, payload.size());
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);
    // curl_easy_setopt(curl, CURLOPT_VERBOSE, 1L); // enable if debugging

    CURLcode res = curl_easy_perform(curl);
    long http_code = 0;
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &http_code);

    curl_slist_free_all(headers);
    curl_easy_cleanup(curl);

    if (res != CURLE_OK) {
        cerr << "❌ CURL error: " << curl_easy_strerror(res) << endl;
        return false;
    }
    if (http_code != 200) {
        cerr << "❌ HTTP error: " << http_code << "\nRaw response: " << response << endl;
        return false;
    }

    try {
        auto jsonResponse = json::parse(response);
        if (jsonResponse.contains("result") && jsonResponse["result"].contains("access_token")) {
            access_token = jsonResponse["result"]["access_token"].get<string>();
            cout << "✅ Authentication successful. Token: " << access_token << endl;
            return true;
        } else {
            cerr << "❌ Missing access_token. Raw: " << response << endl;
            return false;
        }
    } catch (const json::exception &e) {
        cerr << "❌ JSON parse error: " << e.what() << "\nRaw: " << response << endl;
        return false;
    }
}
// bool DeribitAPI::authenticate() {
//     string url = base_url + "public/auth"
//                  "?client_id=" + client_id +
//                  "&client_secret=" + client_secret +
//                  "&grant_type=client_credentials";

//     CURL *curl = curl_easy_init();
//     if (!curl) {
//         cerr << "Failed to initialize CURL." << endl;
//         return false;
//     }

//     string response;
//     struct curl_slist *headers = nullptr;
//     headers = curl_slist_append(headers, "Content-Type: application/json");

//     curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
//     curl_easy_setopt(curl, CURLOPT_POST, 1L); // explicitly POST
//     curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
//     curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
//     curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);

//     CURLcode res = curl_easy_perform(curl);
//     curl_slist_free_all(headers);
//     curl_easy_cleanup(curl);

//     if (res != CURLE_OK) {
//         cerr << "❌ Authentication failed: " << curl_easy_strerror(res) << endl;
//         return false;
//     }

//     try {
//         auto jsonResponse = json::parse(response);
//         if (jsonResponse.contains("result") && jsonResponse["result"].contains("access_token")) {
//             access_token = jsonResponse["result"]["access_token"];
//             cout << "✅ Authentication successful!\n";
//             cout << "Access Token: " << access_token << endl;
//             return true;
//         } else {
//             cerr << "❌ Authentication response missing 'access_token'.\n";
//             cerr << "Raw response: " << response << endl;
//             return false;
//         }
//     } catch (json::parse_error &e) {
//         cerr << "❌ Error parsing authentication response: " << e.what() << endl;
//         cerr << "Raw response: " << response << endl;
//         return false;
//     }
// }
