#pragma once

#include "GEngine/Core/Core.h"
#include "GEngine/Graphics/GraphicsCommon.h"

namespace GEngine
{
	class GraphicsAPI;

	// The renderer and frame graph use this opaque engine resource instead of
	// passing backend handles through their public API.  Native access is only
	// consumed by a GraphicsAPI implementation.
	class GENGINE_API GraphicsResource
	{
	public:
		// Call before mutation outside the declaring graph. Imports do this automatically.
		void InvalidateTransientReuse() { if (auto guard = m_TransientReuse.lock()) *guard = false; }
		virtual ~GraphicsResource() = default;
		virtual GraphicsResourceType GetResourceType() const = 0;
		virtual GraphicsSubresourceMetadata GetSubresourceMetadata() const { return {}; }
		virtual bool RequiresExplicitStateTransition() const { return true; }
		virtual bool IsMemoryAliased() const { return false; }

	private:
		std::weak_ptr<bool> m_TransientReuse;
		friend class RenderGraphResourcePool;
		// Native handles are intentionally private to the device abstraction.  A
		// render feature may declare a resource dependency, but it cannot couple
		// that declaration to a backend handle type.
		virtual void* GetNativeResource() const = 0;
		friend class GraphicsAPI;
	};
}
