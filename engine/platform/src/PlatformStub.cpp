#if !defined(__ANDROID__)

// Host builds compile this translation unit so axion_platform is a real
// (empty) library rather than an INTERFACE fake. All Android entry points
// are declared in headers guarded by __ANDROID__ and simply do not exist
// here — linking them on host is a compile error at the call site, which is
// the honest outcome. Portable platform-independent behavior lives in the
// module it belongs to (input/assets/renderer), not here.
namespace axion::platform {
namespace {
// Anchor symbol so the empty TU is never optimized away entirely.
volatile int g_platformStubAnchor = 0;
}  // namespace
}  // namespace axion::platform

#endif  // !__ANDROID__
