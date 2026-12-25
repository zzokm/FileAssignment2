#ifndef BTREE_H
#define BTREE_H

#include <string>

using namespace std;

void CreateIndexFileFile(string filename, int numberOfRecords);
int InsertNewRecordAtIndex(string filename, int Key, int ByteOffset);
void DisplayIndexFileContent(string filename);
int SearchARecord(string filename, int RecordID);
int DeleteRecordFromIndex(string filename, int Key);

#endif
