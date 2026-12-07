/*
 * Copyright © 2009-2020 Frictional Games
 * 
 * This file is part of Amnesia: The Dark Descent.
 * 
 * Amnesia: The Dark Descent is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version. 

 * Amnesia: The Dark Descent is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 * 
 * You should have received a copy of the GNU General Public License
 * along with Amnesia: The Dark Descent.  If not, see <https://www.gnu.org/licenses/>.
 */

#include "EditorWindowEntityEditBox.h"

#include "EditorWorld.h"
#include "EditorGrid.h"
#include "EntityWrapper.h"

#include "EditorSelection.h"
#include "EditorActionSelection.h"
#include "EditorActionEntity.h"
#include "EditorHelper.h"
#include "EditorWindowViewport.h"
#include "EntityWrapperLight.h"

#include <algorithm>


//----------------------------------------------------------------------------

// Copy absolute properties rather than selection deltas: preserve every stored bit,
// and capture the destination ID so redo never depends on the current selection.
class cEditorActionCopyTransform : public cEditorActionCompoundAction
{
public:
	cEditorActionCopyTransform(cEditorSelection* apSelection) : cEditorActionCompoundAction("Copy transform"), mpSelection(apSelection) {}
	void Do() { cEditorActionCompoundAction::Do(); RefreshSelection(); }
	void Undo() { cEditorActionCompoundAction::Undo(); RefreshSelection(); }
private:
	void RefreshSelection()
	{
		mpSelection->UpdateCenter();
		if(mpSelection->GetNumEntities()==1)
			mpSelection->SetCenterRotation(mpSelection->GetEntities().front()->GetRotation());
		mpSelection->UpdateReferenceTransforms();
	}
	cEditorSelection* mpSelection;
};

enum eTransformCopyOperation
{
	eTransformCopy_Position,
	eTransformCopy_Rotation,
	eTransformCopy_Both
};

static bool HasEditableRotation(iEntityWrapper* apEntity)
{
	if(!apEntity->CanRotate() || apEntity->GetTypeID()==eEditorEntityType_Sound) return false;
	iEntityWrapperLight* pLight = dynamic_cast<iEntityWrapperLight*>(apEntity);
	return pLight==NULL || pLight->GetLightType()!=eEditorEntityLightType_Box;
}

static bool CanCopyTransform(iEntityWrapper* apEntity, int alOperation)
{
	return (alOperation==eTransformCopy_Rotation || apEntity->CanTranslate()) &&
		(alOperation==eTransformCopy_Position || HasEditableRotation(apEntity));
}

class cEntitySelectorTransformCopy : public cEntitySelectorHighlighter
{
public:
	cEntitySelectorTransformCopy(cEditorEditModeSelect* apMode, int alDestination) : cEntitySelectorHighlighter(apMode), mlDestination(alDestination), mlOperation(-1) {}
	int GetOperation() { return mlOperation; }
	void Start(int alOperation)
	{
		if(mlOperation==alOperation && mpEditMode->GetCurrentEntitySelector()==this) { Cancel(); return; }
		mlOperation=alOperation;
		mpEntityUnderPointer=NULL;
		mpEditMode->SetCurrentEntitySelector(this);
	}
	bool Cancel()
	{
		if(mpEditMode->GetCurrentEntitySelector()!=this) return false;
		mpEditMode->SetCurrentEntitySelector(NULL);
		return true;
	}
	void OnSetCurrent(bool abX)
	{
		mpEditMode->SetAllowTransform(!abX);
		if(!abX) { mlOperation=-1; mpEntityUnderPointer=NULL; }
	}
	void OnEditorUpdate() { RefreshPick(); }
	bool OnViewportMouseDown() { RefreshPick(); return true; }
	bool OnViewportMouseUp()
	{
		RefreshPick(); // A click can arrive before any hover update.
		if(mlOperation<0 || mpEntityUnderPointer==NULL) return true;
		iEntityWrapper* pDestination=mpEditMode->GetEditorWorld()->GetEntity(mlDestination);
		cEditorActionCopyTransform* pAction=hplNew(cEditorActionCopyTransform,(mpEditMode->GetEditor()->GetSelection()));
		if(mlOperation!=eTransformCopy_Rotation && pDestination->GetPosition()!=mpEntityUnderPointer->GetPosition())
			pAction->AddAction(pDestination->CreateSetPropertyActionVector3f(eObjVec3f_Position,mpEntityUnderPointer->GetPosition()));
		if(mlOperation!=eTransformCopy_Position && pDestination->GetRotation()!=mpEntityUnderPointer->GetRotation())
			pAction->AddAction(pDestination->CreateSetPropertyActionVector3f(eObjVec3f_Rotation,mpEntityUnderPointer->GetRotation()));
		Cancel();
		if(pAction->IsEmpty()) { hplDelete(pAction); }
		else mpEditMode->GetEditor()->AddAction(pAction);
		return true;
	}
	tWString GetInstruction()
	{
		if(mlOperation<0) return _W("");
		tWString sText = mlOperation==eTransformCopy_Position ? _W("Pick object: copy position") :
			(mlOperation==eTransformCopy_Rotation ? _W("Pick object: copy rotation") : _W("Pick object: copy both"));
		sText += _W("\nEsc / right-click cancels");
		if(mpEntityUnderPointer) sText += _W("\n") + cString::To16Char(mpEntityUnderPointer->GetName());
		return sText;
	}
private:
	bool IsEligible(iEntityWrapper* apEntity)
	{
		return CanCopyTransform(apEntity,mlOperation);
	}
	void RefreshPick()
	{
		mpEntityUnderPointer=NULL;
		cEditorSelection* pSelection=mpEditMode->GetEditor()->GetSelection();
		iEntityWrapper* pDestination=mpEditMode->GetEditorWorld()->GetEntity(mlDestination);
		if(mlOperation<0 || pDestination==NULL || pSelection->GetNumEntities()!=1 || !pSelection->HasEntity(mlDestination) || !IsEligible(pDestination))
		{ Cancel(); return; }
		cEditorWindowViewport* pViewport=mpEditMode->GetEditor()->GetFocusedViewport();
		if(pViewport==NULL) return;
		cEntityPicker* pPicker=mpEditMode->GetEditorWorld()->GetPicker();
		// Use the normal filter, including its compound and visibility semantics.
		mpEditMode->GetFilter()->SetViewport(pViewport);
		pPicker->SetPickFilter(mpEditMode->GetFilter());
		mpRay->SetViewport(pViewport);
		pPicker->SetPickMethod(mpRay);
		pPicker->Update();
		for(int i=0;i<pPicker->GetNumPicks();++i)
		{
			iEntityWrapper* pEntity=pPicker->GetPick(i)->mpEntity;
			if(!IsEligible(pEntity)) continue;
			if(pEntity==pDestination) break;
			mpEntityUnderPointer=pEntity;
			break;
		}
	}
	int mlDestination;
	int mlOperation;
};

int cEditorWindowEntityEditBox::mLastEditedType = -1;
int cEditorWindowEntityEditBox::mCurrentEditedType = -1;
int cEditorWindowEntityEditBox::mlLastTabOpened = -1;

//----------------------------------------------------------------------------

cEditorWindowEntityEditBox::cEditorWindowEntityEditBox(cEditorEditModeSelect* apEditMode,iEntityWrapper* apEntity) : iEditModeWindow(apEditMode)
{
	mpEditMode = apEditMode;
	mpEntity = apEntity;
	if(mpEntity)
		mCurrentEditedType = mpEntity->GetTypeID();
	else
		mCurrentEditedType = -1;
    
	mpTabs = NULL;

	mpInpName = NULL;
	mpInpTag = NULL;
	mpInpActive = NULL;
	mpInpPosition = NULL;
	mpInpScale = NULL;
	mpInpRotation = NULL;

	mpChildHighlighter = NULL;
	mpTransformCopy = NULL;
	mpTransformCopyInstruction = NULL;
	mpTransformCopyCrosshair = NULL;
	for(int i=0;i<3;++i) mvTransformCopyButtons[i] = NULL;
}

cEditorWindowEntityEditBox::~cEditorWindowEntityEditBox()
{
	if(mpTransformCopy)
	{
		mpTransformCopy->Cancel();
		hplDelete(mpTransformCopy);
	}
	if(mpTransformCopyCrosshair) mpSet->GetGui()->DestroyGfx(mpTransformCopyCrosshair);
	if(mpChildHighlighter)
	{
		hplDelete(mpChildHighlighter);
	}
}

//----------------------------------------------------------------------------

void cEditorWindowEntityEditBox::SetUpGeneralTab()
{
	if(mpEntity==NULL)
		return;

/*	cVector3f vPos = cVector3f(10,10,0.1f);
	if(mpInpName)
	{
		mpInpName->SetPosition(vPos);
		vPos.y += mpInpName->GetSize().y+5;
	}
	if(mpInpTag)
	{
		mpInpTag->SetPosition(vPos);
		vPos.y += mpInpTag->GetSize().y+5;
	}
	if(mpInpActive)
	{
		mpInpActive->SetPosition(vPos);
		vPos.y += mpInpActive->GetSize().y+5;
	}
	if(mpInpPosition)
	{
		mpInpPosition->SetPosition(vPos);
		vPos.y += mpInpPosition->GetSize().y+5;
	}
	if(mpInpScale)
	{
		mpInpScale->SetPosition(vPos);
		vPos.y += mpInpScale->GetSize().y+5;
	}
	if(mpInpRotation)
	{
		mpInpRotation->SetPosition(vPos);
		vPos.y += mpInpRotation->GetSize().y+5;
	}

	mvStartFramePos = vPos;*/
}

//----------------------------------------------------------------------------

void cEditorWindowEntityEditBox::AddTransformCopyButton(iEditorInput* apInput, int alOperation)
{
	// Give the header its own button-height row before the XYZ fields.
	// Both shares Rotation's row, so only adjust each input once.
	if(alOperation!=eTransformCopy_Both)
	{
		tWidgetList& lstChildren=apInput->GetHandle()->GetChildren();
		for(tWidgetListIt it=lstChildren.begin();it!=lstChildren.end();++it)
		{
			cVector3f vPos=(*it)->GetLocalPosition();
			vPos.y += vPos.y==0 ? 6.0f : 14.0f;
			(*it)->SetPosition(vPos);
		}
	}
	if(mpTransformCopy==NULL) mpTransformCopy=hplNew(cEntitySelectorTransformCopy,(mpEditMode,mpEntity->GetID()));
	cWidgetButton* pButton=mpSet->CreateWidgetButton(cVector3f(alOperation==eTransformCopy_Both ? 103.0f : 77.0f,0,0.2f),
		cVector2f(alOperation==eTransformCopy_Both ? 42.0f : 20.0f,24),
		alOperation==eTransformCopy_Both ? _W("Both") : _W(""),apInput->GetHandle());
	if(alOperation!=eTransformCopy_Both)
	{
		if(mpTransformCopyCrosshair==NULL)
			mpTransformCopyCrosshair=mpSet->GetGui()->CreateGfxFilledRect(cColor(1,1),eGuiMaterial_Alpha);
		pButton->AddCallback(eGuiMessage_OnDraw,this,kGuiCallback(TransformCopy_OnDraw));
	}
	pButton->SetToggleable(true);
	pButton->SetUserValue(alOperation);
	pButton->SetToolTip(alOperation==eTransformCopy_Position ? _W("Copy position from an object in the viewport") :
		(alOperation==eTransformCopy_Rotation ? _W("Copy rotation from an object in the viewport") : _W("Copy position and rotation from an object in the viewport")));
	pButton->AddCallback(eGuiMessage_ButtonPressed,this,kGuiCallback(TransformCopy_OnPressed));
	mvTransformCopyButtons[alOperation]=pButton;
}

bool cEditorWindowEntityEditBox::TransformCopy_OnDraw(iWidget* apWidget, const cGuiMessageData& aData)
{
	cVector3f vCenter=apWidget->GetGlobalPosition()+cVector3f(10,12,0.1f);
	const cVector2f vOffsets[6]={cVector2f(-6,0),cVector2f(0,-6),cVector2f(-3,-3),cVector2f(-3,3),cVector2f(-3,-3),cVector2f(3,-3)};
	const cVector2f vSizes[6]={cVector2f(13,1),cVector2f(1,13),cVector2f(7,1),cVector2f(7,1),cVector2f(1,7),cVector2f(1,7)};
	for(int i=0;i<6;++i)
		mpSet->DrawGfx(mpTransformCopyCrosshair,vCenter+cVector3f(vOffsets[i].x,vOffsets[i].y,0),vSizes[i],apWidget->IsEnabled() ? cColor(0,1) : cColor(0.5f,1));
	return true;
}
kGuiCallbackDeclaredFuncEnd(cEditorWindowEntityEditBox,TransformCopy_OnDraw);

bool cEditorWindowEntityEditBox::TransformCopy_OnPressed(iWidget* apWidget, const cGuiMessageData& aData)
{
	mpTransformCopy->Start(apWidget->GetUserValue());
	return true;
}
kGuiCallbackDeclaredFuncEnd(cEditorWindowEntityEditBox,TransformCopy_OnPressed);

void cEditorWindowEntityEditBox::AddPropertyName(cWidgetTab* apParentTab)
{
	mpInpName = CreateInputString(0, _W("Name"),"", apParentTab, 140);
	mpInpName->SetCanEdit(mpEntity->IsRenameable());
}

//----------------------------------------------------------------------------

void cEditorWindowEntityEditBox::AddPropertyPosition(cWidgetTab* apParentTab)
{
	tWStringList lstLabels;
	lstLabels.push_back(_W("X"));
	lstLabels.push_back(_W("Y"));
	lstLabels.push_back(_W("Z"));

	mpInpPosition = CreateInputVec3(0, _W("Position"), "", apParentTab, 150, lstLabels, 
									eEditorInputLayoutStyle_ColumnLabelOnTop, mpEditor->GetGrid()->GetSnapSeparation());
	mpInpPosition->SetDecimals(3);
	mpInpPosition->SetCanEdit(mpEntity->CanTranslate());
	AddTransformCopyButton(mpInpPosition, eTransformCopy_Position);
}

//----------------------------------------------------------------------------

void cEditorWindowEntityEditBox::AddPropertyRotation(cWidgetTab* apParentTab)
{
	tWStringList lstLabels;
	lstLabels.push_back(_W("X"));
	lstLabels.push_back(_W("Y"));
	lstLabels.push_back(_W("Z"));

	mpInpRotation = CreateInputVec3(0, _W("Rotation"), "", apParentTab, 150, lstLabels, 
									eEditorInputLayoutStyle_ColumnLabelOnTop,
									cMath::ToDeg(cEditorSelection::GetRotateSnap()));
	mpInpRotation->SetDecimals(3);
	mpInpRotation->SetCanEdit(mpEntity->CanRotate());
	AddTransformCopyButton(mpInpRotation, eTransformCopy_Rotation);
	if(mpInpPosition) AddTransformCopyButton(mpInpRotation, eTransformCopy_Both);
}

//----------------------------------------------------------------------------

void cEditorWindowEntityEditBox::AddPropertyScale(cWidgetTab* apParentTab)
{
	tWStringList lstLabels;
	lstLabels.push_back(_W("X"));
	lstLabels.push_back(_W("Y"));
	lstLabels.push_back(_W("Z"));

	mpInpScale = CreateInputVec3(0, _W("Scale"), "", apParentTab, 150, lstLabels, 
									eEditorInputLayoutStyle_ColumnLabelOnTop, 
									cEditorSelection::GetScaleSnap());
	mpInpScale->SetDecimals(3);
	mpInpScale->SetCanEdit(mpEntity->CanScale());
}

//----------------------------------------------------------------------------

void cEditorWindowEntityEditBox::AddPropertyActive(cWidgetTab* apParentTab)
{
	mpInpActive = CreateInputBool(0, _W("Active"), "", apParentTab);
}

//----------------------------------------------------------------------------

void cEditorWindowEntityEditBox::AddPropertySetAttachments(cWidgetTab* apParentTab)
{
	cVector3f vPos = cVector3f(15,30,0.1f);

	mpChildHighlighter = hplNew(cEntitySelectorHighlighter,(mpEditMode));
	mpChildHighlighter->SetMouseUpCallback(this, kGuiCallback(Child_OnPick));

	const tIntVec& vFilters = mpEntity->GetAttachableTypes();
	for(int i=0;i<(int)vFilters.size();++i)
	{
		iEntityWrapperType* pType = this->mpEditor->GetEditorWorld()->GetEntityTypeByID(vFilters[i]);
		cWidgetButton* pButton = mpSet->CreateWidgetButton(vPos, 20, _W(""), apParentTab);
		pButton->SetToggleable(true);
		pButton->SetUserValue(pType->GetID());
		pButton->SetText(cString::SubW(pType->GetName(),0,2));
		pButton->SetToolTip(pType->GetName());
		pButton->AddCallback(eGuiMessage_ButtonPressed, this, kGuiCallback(InputCallback));
		pButton->SetPressed(true);
		vPos.x+= 25;
		if(vPos.x >160)
		{
			vPos.y += 25;
			vPos.x = 15;
		}

		mvBAttachFilters.push_back(pButton);
	}

	vPos.y += 25;
	vPos.x = 15;
	mpBEditAttachments = mpSet->CreateWidgetButton(vPos, cVector2f(160,25), _W("Attach"), apParentTab);

	mpBEditAttachments->AddCallback(eGuiMessage_ButtonPressed, this, kGuiCallback(InputCallback));

	vPos.y += 28;
	mpBClearAttachments = mpSet->CreateWidgetButton(vPos, cVector2f(160, 25), _W("Clear attachments"), apParentTab);

	mpBClearAttachments->AddCallback(eGuiMessage_ButtonPressed, this, kGuiCallback(InputCallback));
}

//----------------------------------------------------------------------------

bool cEditorWindowEntityEditBox::InputCallback(iWidget* apWidget, const cGuiMessageData& aData)
{
	int lID = mpEntity->GetID();
	iEditorAction* pAction = NULL;
	iEditorWorld* pWorld = mpEditor->GetEditorWorld();

	if(apWidget == mpBEditAttachments)
	{
		// TODO : This is quite temp, but works now
		if(mpEditMode->GetCurrentEntitySelector()==mpChildHighlighter)
		{
			mpEditMode->SetCurrentEntitySelector(NULL);
			mpBEditAttachments->SetText(_W("Attach"));
			if(mlstAttachedChildren!=mpEntity->GetChildren())
			{
				tIntList lstChildIDs;
				cEditorHelper::GetIDsFromEntityList(mlstAttachedChildren, lstChildIDs);
				pAction = hplNew( cEditorActionEntityAttachChildren,(pWorld, lID, lstChildIDs) );
			}

			mpChildHighlighter->Reset();
			mlstAttachedChildren.clear();
		}
		else
		{
			if(mpChildHighlighter->IsAtLeastOneFilterActive())
			{
				mpBEditAttachments->SetText(_W("Done"));
				mpEditMode->SetCurrentEntitySelector(mpChildHighlighter);
				mlstAttachedChildren = mpEntity->GetChildren();
				mpChildHighlighter->SetHighlightedEntities(mlstAttachedChildren);
			}
			else
			{
				mpEditor->ShowMessageBox(_W("Warning"), _W("You must activate at least one filter"), _W("OK"),_W(""),NULL,NULL);
			}
		}
	}
	else if(apWidget==mpBClearAttachments)
	{
		pAction = hplNew( cEditorActionEntityAttachChildren, (pWorld, lID, tIntList()));
	}
	else
	{
		for(int i=0;i<(int)mvBAttachFilters.size();++i)
		{
			cWidgetButton* pButton = mvBAttachFilters[i];
			if(apWidget==pButton)
			{
				mpChildHighlighter->GetFilter()->SetTypeFilter((eEditorEntityType)pButton->GetUserValue(), pButton->IsPressed());
				if(mpChildHighlighter->IsAtLeastOneFilterActive()==false)
				{
					mpEditor->ShowMessageBox(_W("Warning"), _W("You must activate at least one filter"), _W("OK"),_W(""),NULL,NULL);
					mpChildHighlighter->GetFilter()->SetTypeFilter((eEditorEntityType)i, true);
				}

				mpEditor->SetLayoutNeedsUpdate(true);
			}
		}
	}

	mpEditor->AddAction(pAction);

	return true;
}
kGuiCallbackDeclaredFuncEnd(cEditorWindowEntityEditBox, InputCallback);

//----------------------------------------------------------------------------
//----------------------------------------------------------------------------

void cEditorWindowEntityEditBox::OnInitLayout()
{
	mpBGFrame->SetSize(cVector2f(200,620));

	mpTabs = mpSet->CreateWidgetTabFrame(cVector3f(5,10,0.1f),cVector2f(190,600),_W(""), mpBGFrame);

	Create();
	mpTransformCopyInstruction = mpSet->CreateWidgetLabel(cVector3f(10,540,1), cVector2f(180,65), _W(""), mpBGFrame);
	mpTransformCopyInstruction->SetWordWrap(true);
	mpTransformCopyInstruction->SetVisible(false);
}

//----------------------------------------------------------------------------

void cEditorWindowEntityEditBox::OnUpdate(float afTimeStep)
{
	if(mpEntity==NULL)return;
	for(int i=0;i<3;++i)
	{
		if(mvTransformCopyButtons[i])
		{
			bool bEnabled = CanCopyTransform(mpEntity,i);
			mvTransformCopyButtons[i]->SetEnabled(bEnabled);
			mvTransformCopyButtons[i]->SetPressed(mpTransformCopy && mpTransformCopy->GetOperation()==i, false);
		}
	}
	if(mpTransformCopyInstruction)
	{
		bool bPicking=mpTransformCopy && mpTransformCopy->GetOperation()>=0;
		mpTransformCopyInstruction->SetVisible(bPicking);
		mpTransformCopyInstruction->SetText(bPicking ? mpTransformCopy->GetInstruction() : _W(""));
		mpTransformCopyInstruction->SetToolTip(mpTransformCopyInstruction->GetText());
		// Reserve a footer while picking; tab contents remain accessible by scrolling.
		cVector2f vTabSize(190,bPicking ? 520.0f : 600.0f);
		if(mpTabs->GetSize()!=vTabSize) mpTabs->SetSize(vTabSize);
	}

	if(mpInpName)
		mpInpName->SetValue(cString::To16Char(mpEntity->GetName()),false);
	if(mpInpTag)
		mpInpTag->SetValue(cString::To16Char(mpEntity->GetTag()), false);
	if(mpInpActive)
		mpInpActive->SetValue(mpEntity->IsActive(), false);

	if(mpInpPosition)
		mpInpPosition->SetValue(mpEntity->GetPosition(), false);
	if(mpInpRotation)
	{
		cVector3f vRot = mpEntity->GetRotation();
		vRot.x = cMath::ToDeg(vRot.x);
		vRot.y = cMath::ToDeg(vRot.y);
		vRot.z = cMath::ToDeg(vRot.z);
		mpInpRotation->SetValue(vRot, false);
	}
	if(mpInpScale)
		mpInpScale->SetValue(mpEntity->GetScale(), false);

	if(mpChildHighlighter)
	{
		for(int i=0;i<(int)mvBAttachFilters.size();++i)
		{
			cWidgetButton* pButton = mvBAttachFilters[i];
			if(pButton)
				pButton->SetPressed(mpChildHighlighter->GetFilter()->GetTypeFilter((eEditorEntityType)pButton->GetUserValue()), false);
		}
	}
}

//----------------------------------------------------------------------------

void cEditorWindowEntityEditBox::OnSetActive(bool abX)
{
	if(abX)
	{
		if(mCurrentEditedType!=-1 && 
			mLastEditedType==mCurrentEditedType)
			mpTabs->SetTabOnTopByIndex(mlLastTabOpened);
	}
	else
	{
		if(mpTransformCopy) mpTransformCopy->Cancel();
		mLastEditedType = mCurrentEditedType;
		mlLastTabOpened = mpTabs?mpTabs->GetTabOnTopIndex():-1;
	}
}

//----------------------------------------------------------------------------

bool cEditorWindowEntityEditBox::Child_OnPick(iWidget* apWidget, const cGuiMessageData& aData)
{
	iEntityWrapper* pEnt = mpChildHighlighter->GetPickedEntity();
	if(pEnt==NULL)
		return InputCallback(mpBEditAttachments, cGuiMessageData());

	tEntityWrapperListIt it = find(mlstAttachedChildren.begin(), mlstAttachedChildren.end(), pEnt);
	if(it!=mlstAttachedChildren.end())
	{
		mpChildHighlighter->RemoveHighlightedEntity(*it);
		mlstAttachedChildren.erase(it);
	}
	else
	{
		mpChildHighlighter->AddHighlightedEntity(pEnt);
		mlstAttachedChildren.push_back(pEnt);
	}
	return true;
}
kGuiCallbackDeclaredFuncEnd(cEditorWindowEntityEditBox,Child_OnPick);

//----------------------------------------------------------------------------

bool cEditorWindowEntityEditBox::WindowSpecificInputCallback(iEditorInput* apInput)
{
	tIntList lstEntityIDs;
	lstEntityIDs.push_back(mpEntity->GetID());
	iEditorAction* pAction = NULL;
	iEditorWorld* pWorld = mpEditor->GetEditorWorld();

	if(apInput==mpInpName)
	{
		tString sName = cString::To8Char(mpInpName->GetValue());
		if(mpEntity->GetName()!=sName && pWorld->IsNameAvailable(sName)==false)
			mpEditor->ShowMessageBox(_W("Warning"), _W("There is already an object with same name"), _W("OK"), _W(""), NULL, NULL);
		else
            pAction = mpEntity->CreateSetPropertyActionString(eObjStr_Name, sName);
	}
	else if(apInput==mpInpTag)
	{
		tString sTag = cString::To8Char(mpInpTag->GetValue());
		pAction = mpEntity->CreateSetPropertyActionString(eObjStr_Tag, sTag);
	}
	else if(apInput==mpInpActive)
	{
		pAction = mpEntity->CreateSetPropertyActionBool(eObjBool_Active, mpInpActive->GetValue());
	}
	else if(apInput==mpInpPosition)
	{
		pAction = mpEntity->CreateModifyPositionAction(mpEditMode, mpInpPosition->GetValue());
	}
	else if(apInput==mpInpScale)
	{
		pAction = mpEntity->CreateModifyScaleAction(mpEditMode, mpInpScale->GetValue());
	}
	else if(apInput==mpInpRotation)
	{
		cVector3f vRot = mpInpRotation->GetValue();
		vRot.x = cMath::ToRad(vRot.x);
		vRot.y = cMath::ToRad(vRot.y);
		vRot.z = cMath::ToRad(vRot.z);

		pAction = mpEntity->CreateModifyRotationAction(mpEditMode, vRot);
	}
	else
		return false;

	mpEditor->AddAction(pAction);

	return true;
}

//----------------------------------------------------------------------------
//----------------------------------------------------------------------------
//----------------------------------------------------------------------------

cEditorWindowEntityEditBoxUserDefinedEntity::cEditorWindowEntityEditBoxUserDefinedEntity(cEditorEditModeSelect* apEditMode, iEntityWrapperUserDefinedEntity* apVarEntity) : cEditorWindowEntityEditBox(apEditMode, apVarEntity)
{
	mpEntity = apVarEntity;

	mpInputPanel = NULL;
	mbRefreshInputs = false;
}

//----------------------------------------------------------------------------

cEditorWindowEntityEditBoxUserDefinedEntity::~cEditorWindowEntityEditBoxUserDefinedEntity()
{
	hplDelete(mpInputPanel);
}

//----------------------------------------------------------------------------

void cEditorWindowEntityEditBoxUserDefinedEntity::AddInputs(cWidgetTab* apParentTab, const cVector3f& avStartPos)
{
	cVector3f vPos = cVector3f(4,4,0.1f);
	mpFVars = mpSet->CreateWidgetFrame(vPos, apParentTab->GetSize()-cVector2f(12,40), false, apParentTab);

	mpInputPanel = mpEntity->GetClass()->CreateInputPanel(this, mpFVars, false);
	mpInputPanel->SetCallback(this, VarInputCallbackStaticHelper);
}

//----------------------------------------------------------------------------

bool cEditorWindowEntityEditBoxUserDefinedEntity::VarInputCallback(iEditorVarInput* apInput)
{
	iEditorAction* pAction = mpEntity->CreateActionSetUserVariable(apInput->GetVar()->GetName(), apInput->GetInput()->GetValue());
	mpEditor->AddAction(pAction);

	return true;
}

bool cEditorWindowEntityEditBoxUserDefinedEntity::VarInputCallbackStaticHelper(void* apWin, iEditorVarInput* apInput)
{
	cEditorWindowEntityEditBoxUserDefinedEntity* pWin = (cEditorWindowEntityEditBoxUserDefinedEntity*)apWin;
	return pWin->VarInputCallback(apInput);
}

//----------------------------------------------------------------------------

void cEditorWindowEntityEditBoxUserDefinedEntity::OnUpdate(float afTimeStep)
{
	cEditorWindowEntityEditBox::OnUpdate(afTimeStep);

	if(mbRefreshInputs)
	{
		mbRefreshInputs=false;
		hplDelete(mpInputPanel);

		mpInputPanel = mpEntity->GetClass()->CreateInputPanel(this, mpFVars, false);
		mpInputPanel->SetCallback(this, VarInputCallbackStaticHelper);
	}

	mpInputPanel->Update();
}

//----------------------------------------------------------------------------

