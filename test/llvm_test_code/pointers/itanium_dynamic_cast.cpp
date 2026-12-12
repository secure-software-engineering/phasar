extern "C" void *__dynamic_cast(const void *Source, const void *SourceType,
                                 const void *DestinationType,
                                 long SourceToDestinationOffset);

int main() {
  int Object = 0;
  return __dynamic_cast(&Object, nullptr, nullptr, 0) != nullptr;
}
