#pragma once
#include "types.h"

class App;

namespace NodeSpawner
{
    Node* SpawnInputActionNode(App* app);
    Node* SpawnBranchNode(App* app);
    Node* SpawnDoNNode(App* app);
    Node* SpawnOutputActionNode(App* app);
    Node* SpawnPrintStringNode(App* app);
    Node* SpawnMessageNode(App* app);
    Node* SpawnSetTimerNode(App* app);
    Node* SpawnLessNode(App* app);
    Node* SpawnWeirdNode(App* app);
    Node* SpawnTraceByChannelNode(App* app);
    Node* SpawnTreeSequenceNode(App* app);
    Node* SpawnTreeTaskNode(App* app);
    Node* SpawnTreeTask2Node(App* app);
    Node* SpawnComment(App* app);
    Node* SpawnHoudiniTransformNode(App* app);
    Node* SpawnHoudiniGroupNode(App* app);
}

