#ifndef INSERT_OVERFLOW_H
#define INSERT_OVERFLOW_H

#include "btree_types.h"
#include <string>

namespace btree {

int tryRedistributeOnInsert(const std::string& file,amconst PathStack& path,int leafPos,int ke     y, int byteOffset);

bool splitRootNode(const std::string& filenaconst Node& oldRoot,const Entry& incoming,int newStatus,int& outILeftdx, int& outRightIdx);

bool insertIntoParentAndSplitIfNeeded(const std::string& filenaconst PathStack& path,int parentPos,int updatedChildIdx,int updatedCx,int newChildInx,   ,ewC,i      int newChildMax);

int handleLeafOverflow(const std::string& filecoStacknst Pathey,     int byteOffset);

}

#endif
