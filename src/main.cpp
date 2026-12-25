#include "btree.h"

#include <iostream>
#include <sstream>
#include <string>

using namespace std;

bool readLine(const char* prompt, string& line) {
    cout << prompt;
    return static_cast<bool>(getline(cin, line));
}

bool readInt(const char* prompt, int& value) {
    string line;
    while (readLine(prompt, line)) {
        istringstream input(line);
        char extra;
        if (input >> value && !(input >> extra)) {
            return true;
        }

        cout << "Enter a whole number." << endl;
    }

    return false;
}

int main() {
    string filename;
    while (true) {
        cout << endl
                  << "1. Create index file" << endl
                  << "2. Insert record" << endl
                  << "3. Search for record" << endl
                  << "4. Delete record" << endl
                  << "5. Display index file" << endl
                  << "6. Exit" << endl;

        int choice;
        if (!readInt("Choice: ", choice) || choice == 6) {
            return 0;
        }

        if (choice < 1 || choice > 5) {
            cout << "Choose a number from 1 to 6." << endl;
            continue;
        }

        if (choice == 1 || filename.empty()) {
            string selectedFile;
            if (!readLine("Index filename: ", selectedFile)) {
                return 0;
            }

            if (selectedFile.find_first_not_of(" \t") == string::npos) {
                cout << "Enter a filename." << endl;
                continue;
            }

            if (choice == 1) {
                int nodeCount;
                if (!readInt("Number of nodes: ", nodeCount)) {
                    return 0;
                }

                if (nodeCount < 2) {
                    cout << "At least two nodes are required." << endl;
                    continue;
                }
                CreateIndexFileFile(selectedFile, nodeCount);
            }

            filename = selectedFile;
            if (choice == 1) {
                continue;
            }
        }

        if (choice == 5) {
            DisplayIndexFileContent(filename);
            continue;
        }

        int key;
        if (!readInt("Key: ", key)) {
            return 0;
        }

        if (choice == 2) {
            int offset;
            if (!readInt("Byte offset: ", offset)) {
                return 0;
            }

            if (key == -1 || offset < 0) {
                cout << "Node index: -1 (invalid key or byte offset)" << endl;
                continue;
            }

            cout << "Node index: " << InsertNewRecordAtIndex(filename, key, offset) << endl;
        } else if (choice == 3) {
            cout << "Byte offset: " << SearchARecord(filename, key) << endl;
        } else {
            const bool deleted = DeleteRecordFromIndex(filename, key) == 0;
            cout << (deleted ? "Record deleted." : "Record not found or could not be deleted.") << endl;
        }
    }
}
