Scriptname BSSPickNative Hidden
; Private R2 API. Existing BSSNative signatures remain unchanged.
Int Function Budget(Float stamina) Global Native
Bool Function Search(Int id, Float seconds) Global Native
Bool Function IsOurMenu(Int id, Int refID) Global Native
Function Note(String line) Global Native
Int Function ClaimFurnitureAction(Int request, ObjectReference device) Global Native
Int Function ClaimMenuAction(Int request, Armor inventoryItem, Armor visible) Global Native
String Function MenuStatus() Global Native
Int Function InventoryVisit(Int request) Global Native
Function CloseInventory(Int id, Int visit) Global Native
