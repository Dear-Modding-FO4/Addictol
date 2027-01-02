#include <Zlib/AdOwnedInflate.h>
#include <Zlib/Decoders/AdNativeZlibDecoder.h>

namespace Addictol
{
	static_assert(WholeInflateDecoder<LibDeflateZlibBackend>);
	static_assert(StreamingInflateDecoder<ZlibDecoder>);
	static_assert(StreamingInflateDecoder<ZlibNgDecoder>);

	template struct OwnedInflate<NoWholeInflateDecoder, ZlibDecoder>;
	template struct OwnedInflate<NoWholeInflateDecoder, ZlibNgDecoder>;
	template struct OwnedInflate<LibDeflateZlibBackend, ZlibNgDecoder>;
}
