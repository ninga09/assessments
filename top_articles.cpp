#include <iostream>
#include <vector>
#include <string>
#include <algorithm>
#include <regex>

// Depending on the test environment, libcurl is usually pre-installed and available.
// If you are compiling this locally for testing on Windows without C++ libcurl available,
// you might need to dummy it out or link it properly (e.g. g++ -lcurl).
#include <curl/curl.h>

using namespace std;

struct Article {
    string name;
    int num_comments;
};

// Sorts primary by num_comments (decreasing)
// Secondary alphabetically decreasing by article name
bool compareArticles(const Article& a, const Article& b) {
    if (a.num_comments != b.num_comments) {
        return a.num_comments > b.num_comments;
    }
    return a.name > b.name;
}

// cURL callback function for writing received HTTP data into a string
size_t WriteCallback(void* contents, size_t size, size_t nmemb, string* userp) {
    size_t total_size = size * nmemb;
    userp->append((char*)contents, total_size);
    return total_size;
}

// Fetches HTTP GET data using libcurl
string fetchData(const string& url) {
    CURL* curl;
    CURLcode res;
    string readBuffer;

    curl = curl_easy_init();
    if (curl) {
        curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &readBuffer);
        // Important to disable SSL verification in some constrained test environments
        curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0L); 
        res = curl_easy_perform(curl);
        curl_easy_cleanup(curl);
    }
    return readBuffer;
}

// Parses JSON manually to avoid 3rd-party library dependencies (like nlohmann/json)
// Gets the total_pages integer property
int get_total_pages(const string& jsonStr) {
    smatch match;
    regex r("\"total_pages\"\\s*:\\s*(\\d+)");
    if (regex_search(jsonStr, match, r)) {
        return stoi(match[1].str());
    }
    return 1;
}

// Extracts objects inside the "data": [ ... ] array
vector<string> extract_objects(const string& jsonStr) {
    vector<string> objs;
    size_t data_pos = jsonStr.find("\"data\"");
    if (data_pos == string::npos) return objs;
    
    size_t start = jsonStr.find('[', data_pos);
    if (start == string::npos) return objs;
    
    int depth = 0;
    size_t obj_start = 0;
    for (size_t i = start; i < jsonStr.length(); i++) {
        if (jsonStr[i] == '{') {
            if (depth == 0) obj_start = i;
            depth++;
        } else if (jsonStr[i] == '}') {
            depth--;
            if (depth == 0) {
                objs.push_back(jsonStr.substr(obj_start, i - obj_start + 1));
            }
        } else if (jsonStr[i] == ']' && depth == 0) {
            break;
        }
    }
    return objs;
}

// Extracts a string property, properly checking for json "null" values vs valid strings
bool extract_string_field(const string& objArg, const string& field, string& out_val) {
    // Matches properties formatted like "field": "value" or "field": null
    regex r("\"" + field + "\"\\s*:\\s*(null|\"((?:[^\"\\\\]|\\\\.)*)\")");
    smatch match;
    if (regex_search(objArg, match, r)) {
        string val = match[1].str();
        if (val == "null") {
            return false; // represents JSON null
        }
        out_val = match[2].str();
        return true;      // present and is an actual string (could be empty)
    }
    return false; // missing
}

// Extracts an integer property (treats null or missing as 0)
int extract_int_field(const string& objArg, const string& field) {
    regex r("\"" + field + "\"\\s*:\\s*(null|\\d+)");
    smatch match;
    if (regex_search(objArg, match, r)) {
        string val = match[1].str();
        if (val == "null") return 0;
        return stoi(val);
    }
    return 0; // null or absent
}

// Main logic implementation
vector<string> topArticles(int limit) {
    int total_pages = 1; // Start with 1, update after first fetch
    vector<Article> all_articles;
    
    for (int page = 1; page <= total_pages; page++) {
        string url = "https://jsonmock.hackerrank.com/api/articles?page=" + to_string(page);
        string response = fetchData(url);
        
        if (page == 1) {
            total_pages = get_total_pages(response);
            if (total_pages < 1) total_pages = 1; // Fallback bound
        }
        
        vector<string> objects = extract_objects(response);
        for (const string& obj : objects) {
            string title;
            bool has_title = extract_string_field(obj, "title", title);
            
            string story_title;
            bool has_story_title = extract_string_field(obj, "story_title", story_title);
            
            // "If both are null, skip the article"
            if (!has_title && !has_story_title) {
                // However, sometimes titles are physically present as empty strings but logical titles are desired.
                // We'll safely continue as instructed if neither is parsed.
                continue;
            }
            
            // "If title is not null, use title. Otherwise if story_title is not null, use story_title"
            string name = has_title ? title : story_title;
            
            // Skip article explicitly if it evaluates to an empty string since those usually don't represent real articles 
            // (Optional fallback resilience step)
            if (name.empty()) {
                if (has_title && has_story_title && !story_title.empty()) {
                    name = story_title; // Edge case when title="" but story_title is populated
                } else if (!has_title && !has_story_title) {
                    continue;
                }
            }

            // Only track valid non-empty articles as long as either title or story_title allowed it
            if (!name.empty() || has_title || has_story_title) {
                Article a;
                a.name = name;
                a.num_comments = extract_int_field(obj, "num_comments"); // Parses int, safely handles null -> 0
                all_articles.push_back(a);
            }
        }
    }
    
    // Sort logic 
    sort(all_articles.begin(), all_articles.end(), compareArticles);
    
    // Grab top limited articles 
    vector<string> result;
    for (int i = 0; i < limit && i < (int)all_articles.size(); i++) {
        result.push_back(all_articles[i].name);
    }
    
    return result;
}

// Local Testing Driver
int main() {
    // Tests fetching the top 2 articles as requested in the sample
    int limit = 2;
    vector<string> res = topArticles(limit);
    for (const string& article : res) {
        cout << article << endl;
    }
    return 0;
}
