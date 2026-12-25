#pragma once
#include <windows.h>
#include <cstdint>

namespace lume::platform::windows {
enum class DockShellMenuAction : unsigned {
    None, Unavailable, Pin, Unpin, CloseWindow, Settings, Options, Open,
    NewCollection, Remove, CloseDock, NoneMaterial, Liquid, Frosted, Acrylic,
    AddStartMenu, RenameCollection, DeleteCollection, Reveal
};

struct DockShellMenuOptions {
    std::uint32_t actions=0;
    DockShellMenuAction material=DockShellMenuAction::None;
    bool english=false;
};

inline constexpr UINT DockShellMenuResultMessage=WM_APP+0x6c4;
inline constexpr std::uint32_t DockShellMenuBit(DockShellMenuAction action) {
    const auto id=static_cast<unsigned>(action);
    return id>=2&&id<=static_cast<unsigned>(DockShellMenuAction::Reveal)?1u<<id:0;
}
inline constexpr auto DockShellMenuMaterialBits=DockShellMenuBit(DockShellMenuAction::NoneMaterial)|
    DockShellMenuBit(DockShellMenuAction::Liquid)|DockShellMenuBit(DockShellMenuAction::Frosted)|
    DockShellMenuBit(DockShellMenuAction::Acrylic);
inline constexpr bool ValidDockShellMenuOptions(DockShellMenuOptions options) {
    constexpr auto allowed=(DockShellMenuBit(DockShellMenuAction::Reveal)<<1)-4;
    return options.actions&&!(options.actions&~allowed)&&
        (options.material==DockShellMenuAction::None||
         (DockShellMenuBit(options.material)&DockShellMenuMaterialBits));
}

inline bool AppendDockShellMenu(HMENU root,DockShellMenuOptions options,UINT commandBase) {
    using A=DockShellMenuAction;
    if(!ValidDockShellMenuOptions(options))return false;
    const auto menu=CreatePopupMenu();
    if(!menu)return false;
    const auto add=[&](HMENU popup,A action,const wchar_t* zh,const wchar_t* en) {
        return !(options.actions&DockShellMenuBit(action))||
            AppendMenuW(popup,MF_STRING|(action==options.material?MF_CHECKED:0),
                        commandBase+static_cast<UINT>(action),options.english?en:zh);
    };
    bool ok=add(menu,A::Open,L"Открыть",L"Open")&&
        add(menu,A::Reveal,L"Открыть папку с файлом",L"Open file location")&&
        add(menu,A::Pin,L"Закрепить в Dock",L"Pin to Dock")&&
        add(menu,A::Unpin,L"Убрать из Dock",L"Remove from Dock")&&
        add(menu,A::CloseWindow,L"Закрыть окно",L"Close window")&&
        add(menu,A::RenameCollection,L"Переименовать группу",L"Rename collection")&&
        add(menu,A::DeleteCollection,L"Удалить группу",L"Delete collection")&&
        add(menu,A::Remove,L"Убрать",L"Remove")&&
        add(menu,A::NewCollection,L"Новая группа",L"New collection")&&
        add(menu,A::AddStartMenu,L"Добавить меню «Пуск»",L"Add Start menu")&&
        add(menu,A::Options,L"Настройки",L"Options");
    if(ok&&(options.actions&DockShellMenuMaterialBits)){
        const auto material=CreatePopupMenu();
        ok=material&&add(material,A::NoneMaterial,L"Прозрачный",L"Transparent")&&
            add(material,A::Liquid,L"Жидкое стекло",L"Liquid glass")&&
            add(material,A::Frosted,L"Матовое стекло",L"Frosted glass")&&
            add(material,A::Acrylic,L"Акрил",L"Acrylic")&&
            AppendMenuW(menu,MF_POPUP,reinterpret_cast<UINT_PTR>(material),options.english?L"Material":L"Эффект фона");
        if(!ok&&material)DestroyMenu(material);
    }
    ok=ok&&add(menu,A::Settings,L"Настройки Dock",L"Dock settings")&&
        add(menu,A::CloseDock,L"Закрыть Dock",L"Close Dock")&&
        AppendMenuW(root,MF_POPUP,reinterpret_cast<UINT_PTR>(menu),L"LumeDesktop");
    if(!ok)DestroyMenu(menu);
    return ok;
}
}
