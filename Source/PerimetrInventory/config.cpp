class CfgPatches
{
    class PerimetrInventory
    {
        units[] = {"PIM_Vault", "PIM_AccessPoint"};
        weapons[] = {};
        requiredVersion = 0.1;
        requiredAddons[] = {"DZ_Data", "DZ_Scripts", "DZ_Gear_Containers", "DZ_Gear_Camping", "DZ_Characters"};
    };
};
class CfgMods
{
    class PerimetrInventory
    {
        dir = "PerimetrInventory";
        name = "Perimetr Inventory";
        type = "mod";
        dependencies[] = {"World", "Mission"};
        class defs
        {
            class worldScriptModule { value = ""; files[] = {"PerimetrInventory/scripts/4_World"}; };
            class missionScriptModule { value = ""; files[] = {"PerimetrInventory/scripts/5_Mission"}; };
        };
    };
};
class CfgSlots
{
    class Slot_PIM_Pockets { name = "PIM_Pockets"; displayName = "Карманы"; ghostIcon = "set:dayz_inventory image:hips"; };
    class Slot_PIM_Pouch { name = "PIM_Pouch"; displayName = "Подсумок"; ghostIcon = "set:dayz_inventory image:hips"; };
};
class CfgVehicles
{
    class Man;
    class SurvivorBase: Man
    {
        attachments[] += {"PIM_Pockets", "PIM_Pouch"};
    };
    class FirstAidKit;
    class PIM_Pockets: FirstAidKit
    {
        scope = 1;
        displayName = "Карманы";
        inventorySlot[] = {"PIM_Pockets"};
        itemSize[] = {5, 1};
        weight = 0;
        class Cargo { itemsCargoSize[] = {5, 1}; openable = 0; allowOwnedCargoManipulation = 1; };
    };
    class PIM_Pouch4: FirstAidKit
    {
        scope = 2;
        displayName = "Подсумок · 4";
        inventorySlot[] = {"PIM_Pouch"};
        itemSize[] = {2, 2};
        class Cargo { itemsCargoSize[] = {2, 2}; openable = 0; allowOwnedCargoManipulation = 1; };
    };
    class PIM_Pouch6: PIM_Pouch4
    {
        displayName = "Подсумок · 6";
        class Cargo { itemsCargoSize[] = {3, 2}; openable = 0; allowOwnedCargoManipulation = 1; };
    };
    class PIM_Pouch8: PIM_Pouch4
    {
        displayName = "Подсумок · 8";
        class Cargo { itemsCargoSize[] = {4, 2}; openable = 0; allowOwnedCargoManipulation = 1; };
    };
    class PIM_Pouch10: PIM_Pouch4
    {
        displayName = "Подсумок · 10";
        class Cargo { itemsCargoSize[] = {5, 2}; openable = 0; allowOwnedCargoManipulation = 1; };
    };
    class PIM_Pouch12: PIM_Pouch4
    {
        displayName = "Подсумок · 12";
        class Cargo { itemsCargoSize[] = {6, 2}; openable = 0; allowOwnedCargoManipulation = 1; };
    };
    class WoodenCrate;
    class UndergroundStash;
    class PIM_Vault: UndergroundStash
    {
        scope = 2;
        displayName = "Perimetr storage";
        descriptionShort = "";
        inventorySlot[] = {};
        attachments[] = {};
        canBeDigged = 0;
        itemSize[] = {99, 99};
        physLayer = "item_small";
        weight = 100000;
        class Cargo
        {
            itemsCargoSize[] = {10, 12};
            openable = 0;
            allowOwnedCargoManipulation = 1;
        };
    };
    class PIM_AccessPoint: WoodenCrate
    {
        scope = 2;
        displayName = "Р›РёС‡РЅС‹Р№ СЃС…СЂРѕРЅ";
        descriptionShort = "";
        inventorySlot[] = {};
        attachments[] = {};
        class Cargo
        {
            itemsCargoSize[] = {0, 0};
            openable = 0;
        };
    };
};



