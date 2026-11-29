#include "NavbarInputHost.h"
#include "Configuration.h"
#include "MenuAdapters.h"

namespace Navbar::Input
{
	Host TopHost(RE::UI* a_ui)
	{
		if (!a_ui || a_ui->menuStack.empty() || Menus::NavbarExcluded()) {
			return {};
		}
		// This runs for every input batch (and every switch-key event), including
		// in menus without a navbar such as Lockpicking. Resolve each configured
		// host's live instance once, then compare stack entries by identity instead
		// of re-running the full availability/match chain per stack entry.
		const auto&                       config = Configuration::Get();
		constexpr std::size_t             kMaxMenus = 32;  // Enforced by the configuration parser.
		std::array<RE::IMenu*, kMaxMenus> live{};
		const auto                        count = (std::min)(config.menus.size(), kMaxMenus);
		bool                              any = false;
		for (std::size_t i = 0; i < count; ++i) {
			const auto& entry = config.menus[i];
			if (entry.showNavbar && Menus::Available(entry.menu)) {
				live[i] = a_ui->GetMenu(RouteFor(entry.menu).nativeName).get();
				any = any || live[i];
			}
		}
		if (!any) {
			return {};  // No navbar host exists, so none can be on the stack.
		}
		for (auto i = a_ui->menuStack.size(); i > 0; --i) {
			const auto menu = a_ui->menuStack[i - 1];
			if (!menu) {
				continue;
			}
			for (std::size_t j = 0; j < count; ++j) {
				if (live[j] == menu.get() && Menus::Matches(config.menus[j].menu, menu.get())) {
					return { true, config.menus[j].menu, menu->uiMovie.get() };
				}
			}
			if (BlocksNavigation(false, menu->Modal(), menu->UsesCursor(), menu->UsesMenuContext())) {
				return {};
			}
		}
		return {};
	}

}
