Scriptname BSSPickNative Hidden
; Private R2 API. Existing BSSNative signatures remain unchanged.
; Active must also select its rate before the controller reserves an action.
Int Function Budget(Float stamina, Bool activePick = False) Global Native
Bool Function Search(Int id, Float seconds) Global Native
Bool Function IsOurMenu(Int id, Int refID) Global Native
Function Note(String line) Global Native
String Function UntieMessage(String deviceName) Global Native
; Claim functions consume request IDs and return MENU_* codes (zero on rejection).
; Furniture codes are decoded in AcceptFurnitureAction, wearables in QueueEscape.
Int Function ClaimFurnitureAction(Int request, ObjectReference device) Global Native
Int Function ClaimMenuAction(Int request, Armor inventoryItem, Armor visible) Global Native
String Function MenuStatus() Global Native
Int Function InventoryVisit(Int request) Global Native
Function CloseInventory(Int id, Int visit) Global Native

; Positive selection IDs authorize only closure of their original inventory.
; SelectEscape takes an ACTION_* code, SelectedAction returns one or zero if empty.
Int Function SelectEscape(Armor item, Armor rendered, Int operation) Global Native
Armor Function SelectedRestraint() Global Native
Int Function SelectedAction() Global Native
Function ForgetEscape(Armor item) Global Native
Bool Function PressCurrent(Int request) Global Native
Function EndPress(Int request) Global Native
Bool Function BeginEscape(Int id, Int request, Armor rendered, Float value) Global Native
Bool Function AwaitingHud(Int id) Global Native
Function SetEscapeRoot(String path) Global Native

; Use an ACTION_* code to select the Auto cost within a probability effort.
Function StartAutoEscape(Int id, Int operation, Float chance) Global Native
Int Function PartnerCut(Int token, Float chance) Global Native
