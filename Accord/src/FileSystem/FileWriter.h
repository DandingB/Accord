#pragma once
#include <string>
#include "Controls/TrackEditor/Document.h"
#include "Controls/EffectStack/EffectStackEditor.h"

void WriteProjectFile(std::wstring filepath, Document& doc);
void ReadProjectFile(std::wstring filepath, Document& doc);