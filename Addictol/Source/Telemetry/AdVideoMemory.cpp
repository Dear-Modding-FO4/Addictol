#include <Telemetry/AdVideoMemory.h>

#include <RE/B/BSGraphics.h>

#include <dxgi1_4.h>
#include <wrl/client.h>

#undef ERROR

namespace Addictol
{
	namespace
	{
		using Microsoft::WRL::ComPtr;

		[[nodiscard]] ComPtr<IDXGIAdapter3> GameAdapter() noexcept
		{
			const auto* const renderer = RE::BSGraphics::GetRendererData();
			if (!renderer || !renderer->device)
				return {};
			ComPtr<IDXGIDevice> device;
			ComPtr<IDXGIAdapter> adapter;
			ComPtr<IDXGIAdapter3> result;
			if (SUCCEEDED(reinterpret_cast<IUnknown*>(renderer->device)->QueryInterface(device.GetAddressOf())) &&
				SUCCEEDED(device->GetAdapter(adapter.GetAddressOf())))
				(void)adapter.As(&result);
			return result;
		}
	}

	bool Telemetry::ReadVideoMemory(uint64_t& a_used, uint64_t& a_budget) noexcept
	{
		static ComPtr<IDXGIAdapter3> adapter;
		if (!adapter)
			adapter = GameAdapter();
		DXGI_QUERY_VIDEO_MEMORY_INFO info{};
		if (!adapter ||
			FAILED(adapter->QueryVideoMemoryInfo(0, DXGI_MEMORY_SEGMENT_GROUP_LOCAL, &info)) ||
			!info.Budget)
			return false;
		a_used = info.CurrentUsage;
		a_budget = info.Budget;
		return true;
	}
}
