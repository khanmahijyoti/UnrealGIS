// Copyright UnrealGIS. All Rights Reserved.
#include "UnrealGISEditorModule.h"
#include "ToolMenus.h"
#include "DesktopPlatformModule.h"
#include "Framework/Application/SlateApplication.h"
#include "Editor.h"
#include "LevelEditor.h"
#include "Widgets/Input/SNumericEntryBox.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Layout/SScrollBox.h"

#include "OSMMapActor.h"
#include "OSMTypes.h"

#define LOCTEXT_NAMESPACE "FUnrealGISEditorModule"

// ─────────────────────────────────────────────────────────────
// Import Settings Dialog (Slate)
// ─────────────────────────────────────────────────────────────
class SOSMImportDialog : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SOSMImportDialog) {}
		SLATE_ARGUMENT(FString, FilePath)
		SLATE_ARGUMENT(TSharedPtr<SWindow>, ParentWindow)
	SLATE_END_ARGS()

	bool bAccepted = false;
	FOSMImportSettings Settings;
	FString FilePath;
	TSharedPtr<SWindow> ParentWindow;

	void Construct(const FArguments& InArgs)
	{
		FilePath = InArgs._FilePath;
		ParentWindow = InArgs._ParentWindow;

		ChildSlot
		[
			SNew(SVerticalBox)

			// Title
			+ SVerticalBox::Slot().AutoHeight().Padding(8)
			[
				SNew(STextBlock)
				.Text(FText::FromString(FString::Printf(TEXT("Import: %s"), *FPaths::GetCleanFilename(FilePath))))
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 14))
			]

			// Settings
			+ SVerticalBox::Slot().FillHeight(1.f).Padding(8)
			[
				SNew(SScrollBox)
				+ SScrollBox::Slot()
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().Padding(2)
					[ MakeCheckbox(TEXT("Import Buildings"), Settings.bImportBuildings) ]
					+ SVerticalBox::Slot().AutoHeight().Padding(2)
					[ MakeCheckbox(TEXT("Extrude Buildings"), Settings.bExtrudeBuildings) ]
					+ SVerticalBox::Slot().AutoHeight().Padding(2)
					[ MakeCheckbox(TEXT("Import Roads"), Settings.bImportRoads) ]
					+ SVerticalBox::Slot().AutoHeight().Padding(2)
					[ MakeCheckbox(TEXT("Import Areas"), Settings.bImportAreas) ]
					+ SVerticalBox::Slot().AutoHeight().Padding(4)
					[ MakeFloatRow(TEXT("Default Height (cm)"), Settings.DefaultBuildingHeight) ]
					+ SVerticalBox::Slot().AutoHeight().Padding(4)
					[ MakeFloatRow(TEXT("Level Height (cm)"), Settings.LevelHeight) ]
					+ SVerticalBox::Slot().AutoHeight().Padding(4)
					[ MakeFloatRow(TEXT("Height Variation (cm)"), Settings.RandomHeightVariation) ]
					+ SVerticalBox::Slot().AutoHeight().Padding(4)
					[ MakeFloatRow(TEXT("Road Width (cm)"), Settings.RoadWidth) ]
					+ SVerticalBox::Slot().AutoHeight().Padding(4)
					[ MakeFloatRow(TEXT("World Scale"), Settings.WorldScale) ]
				]
			]

			// Buttons
			+ SVerticalBox::Slot().AutoHeight().Padding(8)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.f)
				+ SHorizontalBox::Slot().AutoWidth().Padding(4)
				[
					SNew(SButton)
					.Text(LOCTEXT("ImportBtn", "Import"))
					.OnClicked_Lambda([this]()
					{
						bAccepted = true;
						if (ParentWindow.IsValid()) ParentWindow->RequestDestroyWindow();
						return FReply::Handled();
					})
				]
				+ SHorizontalBox::Slot().AutoWidth().Padding(4)
				[
					SNew(SButton)
					.Text(LOCTEXT("CancelBtn", "Cancel"))
					.OnClicked_Lambda([this]()
					{
						bAccepted = false;
						if (ParentWindow.IsValid()) ParentWindow->RequestDestroyWindow();
						return FReply::Handled();
					})
				]
			]
		];
	}

private:
	TSharedRef<SWidget> MakeCheckbox(const TCHAR* Label, bool& Value)
	{
		return SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[
				SNew(SCheckBox)
				.IsChecked_Lambda([&Value]() { return Value ? ECheckBoxState::Checked : ECheckBoxState::Unchecked; })
				.OnCheckStateChanged_Lambda([&Value](ECheckBoxState S) { Value = (S == ECheckBoxState::Checked); })
			]
			+ SHorizontalBox::Slot().Padding(4, 0).VAlign(VAlign_Center)
			[
				SNew(STextBlock).Text(FText::FromString(Label))
			];
	}

	TSharedRef<SWidget> MakeFloatRow(const TCHAR* Label, float& Value)
	{
		return SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(0.5f).VAlign(VAlign_Center)
			[
				SNew(STextBlock).Text(FText::FromString(Label))
			]
			+ SHorizontalBox::Slot().FillWidth(0.5f)
			[
				SNew(SNumericEntryBox<float>)
				.Value_Lambda([&Value]() { return Value; })
				.OnValueCommitted_Lambda([&Value](float V, ETextCommit::Type) { Value = V; })
			];
	}
};

// ─────────────────────────────────────────────────────────────
// Module Implementation
// ─────────────────────────────────────────────────────────────
void FUnrealGISEditorModule::StartupModule()
{
	UToolMenus::RegisterStartupCallback(
		FSimpleMulticastDelegate::FDelegate::CreateRaw(this, &FUnrealGISEditorModule::RegisterMenus));
	UE_LOG(LogTemp, Log, TEXT("UnrealGIS: Editor module loaded."));
}

void FUnrealGISEditorModule::ShutdownModule()
{
	UToolMenus::UnRegisterStartupCallback(this);
	UToolMenus::UnregisterOwner(this);
}

void FUnrealGISEditorModule::RegisterMenus()
{
	// Add "GIS" top-level menu to the level editor menu bar
	UToolMenu* MenuBar = UToolMenus::Get()->ExtendMenu("LevelEditor.MainMenu");
	if (!MenuBar) return;

	FToolMenuSection& Section = MenuBar->FindOrAddSection("GISMenu");
	Section.AddSubMenu(
		"GIS",
		LOCTEXT("GISMenu", "GIS"),
		LOCTEXT("GISMenuTooltip", "Geographic Information System tools"),
		FNewToolMenuDelegate::CreateLambda([this](UToolMenu* SubMenu)
		{
			FToolMenuSection& ImportSection = SubMenu->FindOrAddSection("Import");
			ImportSection.AddMenuEntry(
				"ImportOSM",
				LOCTEXT("ImportOSM", "Import OSM File (.osm)"),
				LOCTEXT("ImportOSMTooltip", "Import an OpenStreetMap XML file and generate a 3D map"),
				FSlateIcon(),
				FUIAction(FExecuteAction::CreateRaw(this, &FUnrealGISEditorModule::OnImportOSM))
			);
		})
	);
}

void FUnrealGISEditorModule::OnImportOSM()
{
	// 1. Open file dialog
	IDesktopPlatform* Desktop = FDesktopPlatformModule::Get();
	if (!Desktop) return;

	TArray<FString> Files;
	const void* ParentHandle = FSlateApplication::Get().FindBestParentWindowHandleForDialogs(nullptr);
	bool bPicked = Desktop->OpenFileDialog(
		ParentHandle,
		TEXT("Select OSM File"),
		FPaths::ProjectDir(),
		TEXT(""),
		TEXT("OSM Files (*.osm)|*.osm|XML Files (*.xml)|*.xml|All Files (*.*)|*.*"),
		0,
		Files
	);

	if (!bPicked || Files.Num() == 0) return;
	FString FilePath = Files[0];

	// 2. Show import settings dialog
	TSharedRef<SWindow> Window = SNew(SWindow)
		.Title(LOCTEXT("ImportOSMTitle", "Import OpenStreetMap"))
		.ClientSize(FVector2D(420, 480))
		.SupportsMaximize(false)
		.SupportsMinimize(false);

	TSharedRef<SOSMImportDialog> Dialog = SNew(SOSMImportDialog)
		.FilePath(FilePath)
		.ParentWindow(Window);

	Window->SetContent(Dialog);
	GEditor->EditorAddModalWindow(Window);

	if (!Dialog->bAccepted) return;

	// 3. Spawn actor and import
	UWorld* World = GEditor->GetEditorWorldContext().World();
	if (!World) return;

	FActorSpawnParameters Params;
	Params.Name = FName(*FPaths::GetBaseFilename(FilePath));
	AOSMMapActor* MapActor = World->SpawnActor<AOSMMapActor>(
		AOSMMapActor::StaticClass(), FTransform::Identity, Params);

	if (MapActor)
	{
		bool bSuccess = MapActor->ImportOSMFile(FilePath, Dialog->Settings);
		if (bSuccess)
		{
			// Select the new actor
			GEditor->SelectNone(true, true, false);
			GEditor->SelectActor(MapActor, true, true);
			GEditor->MoveViewportCamerasToActor(*MapActor, false);

			FString Msg = FString::Printf(TEXT("OSM import successful: %d nodes, %d ways"),
				MapActor->ParsedData.Nodes.Num(), MapActor->ParsedData.Ways.Num());
			UE_LOG(LogTemp, Log, TEXT("UnrealGIS: %s"), *Msg);
			FMessageDialog::Open(EAppMsgType::Ok, FText::FromString(Msg));
		}
		else
		{
			MapActor->Destroy();
			FMessageDialog::Open(EAppMsgType::Ok,
				LOCTEXT("ImportFailed", "OSM import failed. Check the Output Log for details."));
		}
	}
}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FUnrealGISEditorModule, UnrealGISEditor)
