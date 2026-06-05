// Copyright UnrealGIS. All Rights Reserved.
#include "OSMParser.h"
#include "XmlFile.h"
#include "Misc/FileHelper.h"

bool FOSMParser::ParseFile(const FString& FilePath, FOSMData& OutData)
{
	FString XmlContent;
	if (!FFileHelper::LoadFileToString(XmlContent, *FilePath))
	{
		UE_LOG(LogTemp, Error, TEXT("UnrealGIS: Failed to read file: %s"), *FilePath);
		return false;
	}
	return ParseString(XmlContent, OutData);
}

bool FOSMParser::ParseString(const FString& XmlContent, FOSMData& OutData)
{
	FXmlFile XmlFile(XmlContent, EConstructMethod::ConstructFromBuffer);
	if (!XmlFile.IsValid())
	{
		UE_LOG(LogTemp, Error, TEXT("UnrealGIS: Invalid XML: %s"), *XmlFile.GetLastError());
		return false;
	}

	const FXmlNode* Root = XmlFile.GetRootNode();
	if (!Root)
	{
		UE_LOG(LogTemp, Error, TEXT("UnrealGIS: No root XML node found."));
		return false;
	}

	OutData = FOSMData();
	int32 NodeCount = 0, WayCount = 0, RelCount = 0;

	for (const FXmlNode* Child : Root->GetChildrenNodes())
	{
		const FString Tag = Child->GetTag().ToLower();

		// --- Bounds ---
		if (Tag == TEXT("bounds"))
		{
			OutData.Bounds.MinLat = FCString::Atod(*Child->GetAttribute(TEXT("minlat")));
			OutData.Bounds.MinLon = FCString::Atod(*Child->GetAttribute(TEXT("minlon")));
			OutData.Bounds.MaxLat = FCString::Atod(*Child->GetAttribute(TEXT("maxlat")));
			OutData.Bounds.MaxLon = FCString::Atod(*Child->GetAttribute(TEXT("maxlon")));
		}
		// --- Node ---
		else if (Tag == TEXT("node"))
		{
			FOSMNode Node;
			Node.Id = FCString::Atoi64(*Child->GetAttribute(TEXT("id")));
			Node.Latitude = FCString::Atod(*Child->GetAttribute(TEXT("lat")));
			Node.Longitude = FCString::Atod(*Child->GetAttribute(TEXT("lon")));

			for (const FXmlNode* Sub : Child->GetChildrenNodes())
			{
				if (Sub->GetTag().ToLower() == TEXT("tag"))
				{
					Node.Tags.Add(Sub->GetAttribute(TEXT("k")), Sub->GetAttribute(TEXT("v")));
				}
			}
			OutData.Nodes.Add(Node.Id, Node);
			NodeCount++;
		}
		// --- Way ---
		else if (Tag == TEXT("way"))
		{
			FOSMWay Way;
			Way.Id = FCString::Atoi64(*Child->GetAttribute(TEXT("id")));

			for (const FXmlNode* Sub : Child->GetChildrenNodes())
			{
				const FString SubTag = Sub->GetTag().ToLower();
				if (SubTag == TEXT("nd"))
				{
					int64 Ref = FCString::Atoi64(*Sub->GetAttribute(TEXT("ref")));
					Way.NodeIds.Add(Ref);
				}
				else if (SubTag == TEXT("tag"))
				{
					Way.Tags.Add(Sub->GetAttribute(TEXT("k")), Sub->GetAttribute(TEXT("v")));
				}
			}
			OutData.Ways.Add(Way);
			WayCount++;
		}
		// --- Relation ---
		else if (Tag == TEXT("relation"))
		{
			FOSMRelation Relation;
			Relation.Id = FCString::Atoi64(*Child->GetAttribute(TEXT("id")));

			for (const FXmlNode* Sub : Child->GetChildrenNodes())
			{
				const FString SubTag = Sub->GetTag().ToLower();
				if (SubTag == TEXT("member"))
				{
					FOSMRelationMember Member;
					Member.Type = Sub->GetAttribute(TEXT("type"));
					Member.Ref = FCString::Atoi64(*Sub->GetAttribute(TEXT("ref")));
					Member.Role = Sub->GetAttribute(TEXT("role"));
					Relation.Members.Add(Member);
				}
				else if (SubTag == TEXT("tag"))
				{
					Relation.Tags.Add(Sub->GetAttribute(TEXT("k")), Sub->GetAttribute(TEXT("v")));
				}
			}
			OutData.Relations.Add(Relation);
			RelCount++;
		}
	}

	// Auto-compute bounds from nodes if not provided in XML
	if (!OutData.Bounds.IsValid() && OutData.Nodes.Num() > 0)
	{
		double MinLat = MAX_dbl, MaxLat = -MAX_dbl;
		double MinLon = MAX_dbl, MaxLon = -MAX_dbl;
		for (const auto& Pair : OutData.Nodes)
		{
			MinLat = FMath::Min(MinLat, Pair.Value.Latitude);
			MaxLat = FMath::Max(MaxLat, Pair.Value.Latitude);
			MinLon = FMath::Min(MinLon, Pair.Value.Longitude);
			MaxLon = FMath::Max(MaxLon, Pair.Value.Longitude);
		}
		OutData.Bounds.MinLat = MinLat;
		OutData.Bounds.MaxLat = MaxLat;
		OutData.Bounds.MinLon = MinLon;
		OutData.Bounds.MaxLon = MaxLon;
	}

	UE_LOG(LogTemp, Log, TEXT("UnrealGIS: Parsed %d nodes, %d ways, %d relations."), NodeCount, WayCount, RelCount);
	return true;
}
