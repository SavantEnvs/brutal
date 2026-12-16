// Glob matcher. The input is "<pattern>\0<subject>"; with no NUL the whole input is the pattern,
// matched against an empty subject.
#include <brutal-glob>

int LLVMFuzzerTestOneInput(uint8_t const *data, size_t size)
{
    size_t split = 0;
    while (split < size && data[split] != 0)
    {
        split++;
    }

    Str pattern = str_n$(split, (char const *)data);
    Str subject = split < size ? str_n$(size - split - 1, (char const *)data + split + 1) : str$("");
    glob_match_str(pattern, subject);
    return 0;
}
