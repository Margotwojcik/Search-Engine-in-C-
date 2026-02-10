#include <iostream>
#include <vector>
#include <unordered_map>
#include <unordered_set>
#include <sstream>
#include <fstream>
#include <algorithm>
#include <cctype>
#include <string>
#include <cmath>

using namespace std;

// =====================
// Document structure
// =====================
struct Document {
    int id;
    string title;
    string content;
    string category;
    string date;
};

// =====================
// Helper functions
// =====================
string toLower(const string& text) {
    string result;
    for (char c : text)
        result += tolower(c);
    return result;
}

// Levenshtein Distance for fuzzy search
int levenshtein(const string &s1, const string &s2) {
    int m = s1.size(), n = s2.size();
    vector<vector<int>> dp(m + 1, vector<int>(n + 1));

    for (int i = 0; i <= m; i++) dp[i][0] = i;
    for (int j = 0; j <= n; j++) dp[0][j] = j;

    for (int i = 1; i <= m; i++)
        for (int j = 1; j <= n; j++)
            dp[i][j] = min({dp[i - 1][j] + 1,
                            dp[i][j - 1] + 1,
                            dp[i - 1][j - 1] + (s1[i - 1] != s2[j - 1])});
    return dp[m][n];
}

// Highlight words in snippet with **word**
string highlightWords(const string& snippet, const vector<string>& words) {
    string highlighted = snippet;
    for (const string& word : words) {
        string lowerWord = toLower(word);
        string::size_type pos = 0;
        string snippetLower = toLower(highlighted);
        while ((pos = snippetLower.find(lowerWord, pos)) != string::npos) {
            highlighted.insert(pos, "**");
            highlighted.insert(pos + 2 + word.size(), "**");
            pos += 4 + word.size();
            snippetLower = toLower(highlighted);
        }
    }
    return highlighted;
}
//
// Extract snippet around first occurrence of any query word
string getSnippet(const string& content, const vector<string>& words, size_t maxLength = 80) {
    string lowerContent = toLower(content);
    size_t pos = string::npos;
    for (const string& word : words) {
        size_t p = lowerContent.find(toLower(word));
        if (p != string::npos) {
            if (pos == string::npos || p < pos)
                pos = p;
        }
    }
    if (pos == string::npos)
        return content.substr(0, maxLength) + "...";
    size_t start = (pos > 20) ? pos - 20 : 0;
    size_t end = min(start + maxLength, content.size());
    return content.substr(start, end - start) + "...";
}

// Remove stop words
unordered_set<string> stopWords = {"the","is","and","a","an","of","in","for","on","with","to","from","by","are","it","as"};

// =====================
// Search Engine class
// =====================
class SearchEngine {
private:
    vector<Document> documents;
    unordered_map<string, unordered_map<int,int>> invertedIndex;
    unordered_map<string, vector<int>> categoryIndex;

    vector<string> tokenize(const string& text) {
        vector<string> words;
        string clean;
        for (char c : text) {
            if (isalnum(c))
                clean += tolower(c);
            else
                clean += ' ';
        }
        stringstream ss(clean);
        string word;
        while (ss >> word) {
            if (stopWords.find(word) == stopWords.end())
                words.push_back(word);
        }
        return words;
    }

public:
    void loadFromFile(const string& filename) {
        ifstream file(filename);
        if (!file) {
            cout << "Cannot open file: " << filename << endl;
            return;
        }
        string line;
        while (getline(file, line)) {
            stringstream ss(line);
            Document doc;
            string id;
            getline(ss, id, '|');
            doc.id = stoi(id);
            getline(ss, doc.title, '|');
            getline(ss, doc.content, '|');
            getline(ss, doc.category, '|');
            getline(ss, doc.date, '|');
            doc.category = toLower(doc.category);

            documents.push_back(doc);
            indexDocument(doc);
        }
        cout << "Documents loaded: " << documents.size() << endl;
    }

    void indexDocument(const Document& doc) {
        for (const auto& word : tokenize(doc.content))
            invertedIndex[word][doc.id]++;
        categoryIndex[doc.category].push_back(doc.id);
    }

    void addDocument(const Document& doc) {
        documents.push_back(doc);
        indexDocument(doc);
        cout << "Document added: " << doc.title << endl;
    }

    void search(const string& rawQuery, string category = "", string dateFrom = "", string dateTo = "") {
        if (rawQuery.empty()) {
            cout << "Empty query.\n";
            return;
        }

        category = toLower(category);
        string query = rawQuery;

        // Parse AND / OR / NOT
        vector<string> mustInclude, shouldInclude, mustNotInclude;
        stringstream ss(query);
        string word;
        string op = "OR"; // default
        while (ss >> word) {
            string up = toLower(word);
            if (up == "and") op = "AND";
            else if (up == "or") op = "OR";
            else if (up == "not") op = "NOT";
            else {
                if (op == "AND") mustInclude.push_back(word);
                else if (op == "NOT") mustNotInclude.push_back(word);
                else shouldInclude.push_back(word);
            }
        }

        unordered_map<int,int> scores;
        for (auto& pair : invertedIndex) {
            string idxWord = pair.first;
            for (auto& docPair : pair.second) {
                int docId = docPair.first;
                int count = docPair.second;

                // Fuzzy match
                for (const string& qWord : mustInclude) {
                    if (levenshtein(toLower(qWord), idxWord) <= 1)
                        scores[docId] += count * 2; // higher weight for AND
                }
                for (const string& qWord : shouldInclude) {
                    if (levenshtein(toLower(qWord), idxWord) <= 1)
                        scores[docId] += count;
                }
                for (const string& qWord : mustNotInclude) {
                    if (levenshtein(toLower(qWord), idxWord) <= 1)
                        scores[docId] = -1000; // disqualify
                }
            }
        }

        // Remove disqualified
        for (auto it = scores.begin(); it != scores.end();) {
            if (it->second < 0) it = scores.erase(it);
            else ++it;
        }

        // Filter by category/date
        vector<pair<int,int>> results;
        for (auto& pair : scores) {
            const Document& doc = documents[pair.first];
            if (!category.empty() && doc.category != category) continue;
            if (!dateFrom.empty() && doc.date < dateFrom) continue;
            if (!dateTo.empty() && doc.date > dateTo) continue;
            results.push_back(pair);
        }

        if (results.empty()) {
            cout << "No results found.\n";
            return;
        }

        // Sort by score then date
        sort(results.begin(), results.end(), [&](auto& a, auto& b) {
            const Document& docA = documents[a.first];
            const Document& docB = documents[b.first];
            if (a.second != b.second) return a.second > b.second;
            return docA.date > docB.date;
        });

        // Display top 5 results
        const int LIMIT = 5;
        int shown = 0;
        cout << "\nSearch results:\n";
        for (auto& res : results) {
            const Document& doc = documents[res.first];
            vector<string> queryWords = mustInclude;
            queryWords.insert(queryWords.end(), shouldInclude.begin(), shouldInclude.end());
            string snippet = getSnippet(doc.content, queryWords);
            snippet = highlightWords(snippet, queryWords);

            cout << "Title: " << doc.title << endl;
            cout << "Category: " << doc.category << endl;
            cout << "Date: " << doc.date << endl;
            cout << "Score: " << res.second << endl;
            cout << "Snippet: " << snippet << endl;
            cout << "------------------------\n";
            if (++shown == LIMIT) break;
        }
    }
};

// =====================
// Main
// =====================
int main() {
    SearchEngine engine;
    engine.loadFromFile("documents.txt");

    int choice;
    do {
        cout << "\n1. Search\n2. Add Document\n0. Exit\nChoice: ";
        cin >> choice;
        cin.ignore();

        if (choice == 1) {
            string query, category, dateFrom, dateTo;
            cout << "Enter search query (use AND/OR/NOT): ";
            getline(cin, query);
            cout << "Enter category (optional): ";
            getline(cin, category);
            cout << "Enter start date YYYY-MM-DD (optional): ";
            getline(cin, dateFrom);
            cout << "Enter end date YYYY-MM-DD (optional): ";
            getline(cin, dateTo);

            engine.search(query, category, dateFrom, dateTo);
        }
        else if (choice == 2) {
            Document doc;
            string id;
            cout << "Enter document ID: "; cin >> id; cin.ignore();
            doc.id = stoi(id);
            cout << "Enter title: "; getline(cin, doc.title);
            cout << "Enter content: "; getline(cin, doc.content);
            cout << "Enter category: "; getline(cin, doc.category);
            cout << "Enter date YYYY-MM-DD: "; getline(cin, doc.date);

            engine.addDocument(doc);
        }
    } while (choice != 0);

    return 0;
}
