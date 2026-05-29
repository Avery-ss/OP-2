#include <iostream>
#include <fstream>
#include <vector>
#include <algorithm>
#include <string>
#include <climits>
using namespace std;

struct Request {
    vector<pair<int, int>> wallet;
    int amount;
    string strategy;
};

struct Parser {
    string text;
    int pos = 0;
    Parser(const string& str) : text(str) {}
    void skipSpaces() {
        while (pos < (int)text.size() && isspace(text[pos])) {
            pos++;
        }
    }

    bool check(char c) {
        skipSpaces();
        if (pos < (int)text.size() && text[pos] == c) {
            pos++;
            return true;
        }
        return false;
    }

    string readString() {
        skipSpaces();
        check('"');
        string result;
        while (pos < (int)text.size() && text[pos] != '"') {
            result += text[pos++];
        }
        check('"');
        return result;
    }

    int readInt() {
        skipSpaces();
        int number = 0;
        while (pos < (int)text.size() && isdigit(text[pos])) {
            number = number * 10 + (text[pos++] - '0');
        }
        return number;
    }

    vector<pair<int, int>> readWallet() {
        vector<pair<int, int>> wallet;
        check('[');
        while (true) {
            skipSpaces();
            if (check(']')) {
                break;
            }
            check('[');
            int money = readInt();
            check(',');
            int count = readInt();
            check(']');
            wallet.push_back({money, count});
            skipSpaces();
            check(',');
        }
        return wallet;
    }

    Request readRequest() {
        Request data;
        check('{');
        while (true) {
            skipSpaces();
            if (check('}')) {
                break;
            }
            string key = readString();
            check(':');
            if (key == "wallet") {
                data.wallet = readWallet();
            }
            else if (key == "amount") {
                data.amount = readInt();
            }
            else if (key == "strategy") {
                data.strategy = readString();
            }
            skipSpaces();
            check(',');
        }
        return data;
    }
    vector<Request> parse() {
        vector<Request> allData;
        check('[');
        while (true) {
            skipSpaces();

            if (check(']')) {
                break;
            }

            allData.push_back(readRequest());

            skipSpaces();

            check(',');
        }
        return allData;
    }
};

struct Solution {
    vector<int> answer;
    bool found = false;
};

bool checkMAX(
    const vector<int>& first,
    const vector<int>& second,
    const vector<int>& money
) {
    for (int i = (int)money.size() - 1; i >= 0; --i) {
        if (first[i] != second[i]) {
            return first[i] > second[i];
        }
    }
    return false;
}

bool checkMIN(
    const vector<int>& first,
    const vector<int>& second,
    const vector<int>& money
) {
    for (int i = 0; i < (int)money.size(); ++i) {
        if (first[i] != second[i]) {
            return first[i] > second[i];
        }
    }
    return false;
}

bool checkUNIFORM(
    const vector<int>& first,
    const vector<int>& second
) {
    auto getDiff = [](const vector<int>& nums) {
        int minNum = INT_MAX;
        int maxNum = INT_MIN;
        for (int x : nums) {
            minNum = min(minNum, x);
            maxNum = max(maxNum, x);
        }
        return maxNum - minNum;
    };

    int diffFirst = getDiff(first);
    int diffSecond = getDiff(second);

    if (diffFirst != diffSecond) {
        return diffFirst < diffSecond;
    }

    for (int i = 0; i < (int)first.size(); ++i) {
        if (first[i] != second[i]) {
            return first[i] > second[i];
        }
    }
    return false;
}

void search(
    int pos,
    int left,
    const vector<int>& money,
    const vector<int>& limits,
    vector<int>& now,
    Solution& best,
    const string& strategy
) {
    if (left == 0) {
        if (!best.found) {
            best.found = true;
            best.answer = now;
        }
        else {
            bool better = false;

            if (strategy == "MAX") {
                better = checkMAX(now, best.answer, money);
            }
            else if (strategy == "MIN") {
                better = checkMIN(now, best.answer, money);
            }
            else {
                better = checkUNIFORM(now, best.answer);
            }

            if (better) {
                best.answer = now;
            }
        }

        return;
    }

    if (pos == (int)money.size()) {
        return;
    }

    int value = money[pos];
    int maxCount = min(limits[pos], left / value);

    for (int cnt = 0; cnt <= maxCount; ++cnt) {
        now[pos] = cnt;

        search(
            pos + 1,
            left - cnt * value,
            money,
            limits,
            now,
            best,
            strategy
        );

        now[pos] = 0;
    }
}

void writeAnswer(
    const vector<Solution>& answers,
    const vector<vector<int>>& allMoney
) {
    ofstream out("output.json");

    out << "[\n";

    for (size_t i = 0; i < answers.size(); ++i) {
        out << "  {\n";
        out << "    \"dispense\": ";

        if (!answers[i].found) {
            out << "[]";
        }
        else {
            out << "[";

            bool first = true;

            for (size_t j = 0; j < answers[i].answer.size(); ++j) {
                if (answers[i].answer[j] > 0) {
                    if (!first) {
                        out << ", ";
                    }

                    out << "[" << allMoney[i][j]
                        << ", " << answers[i].answer[j] << "]";

                    first = false;
                }
            }
            out << "]";
        }
        out << "\n  }";

        if (i + 1 != answers.size()) {
            out << ",";
        }
        out << "\n";
    }
    out << "]\n";
}

int main() {
    ifstream in("input.json");

    if (!in.is_open()) {
        return 1;
    }

    string json(
        (istreambuf_iterator<char>(in)),
        istreambuf_iterator<char>()
    );

    Parser parser(json);
    vector<Request> requests = parser.parse();
    vector<Solution> answers;
    vector<vector<int>> allMoney;

    for (const auto& data : requests) {
        vector<int> money;
        vector<int> limits;
        for (auto val : data.wallet) {
            money.push_back(val.first);
            limits.push_back(val.second);
        }
        vector<int> now(money.size(), 0);
        Solution best;

        search(
            0,
            data.amount,
            money,
            limits,
            now,
            best,
            data.strategy
        );
        answers.push_back(best);
        allMoney.push_back(money);
    }
    writeAnswer(answers, allMoney);
    return 0;
}