#ifndef BTREE_H
#define BTREE_H

#include <string>

void CreateIndexFileFile(std::string filename, int numberOfRecords);
int InsertNewRecordAtIndex(std::string filename, int Key, int ByteOffset);
void DisplayIndexFileContent(std::string filename);
int SearchARecord(std::string filename, int RecordID);
int DeleteRecordFromIndex(std::string filename, int Key);

#endif
