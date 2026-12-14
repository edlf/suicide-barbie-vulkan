#include <Modules/mutant/mutant.h>
#include <Modules/mutant/binary_io.h>

namespace mutalisk
{
namespace data
{

template <typename In> In &operator>>(In &i, gpu_mesh &data)
{
    clear(data);

    try
    {
        unsigned const versionMatches = (data.Version == i.readDword());
        ASSERT(versionMatches);
        (void)versionMatches;

        i >> data.base();

        data.vertexFormat = i.readDword();
        data.primitiveType = i.readDword();
        data.skinInfo = 0;
        if (i.readBool())
        {
            data.skinInfo = new skin_info;
            i >> *data.skinInfo;
        }
    }
    catch (mutant::EIoEof &)
    {
        mutant::mutant_throw("Unexpected end-of-file (file may be corrupted)");
    }
    catch (mutant::EIoError &)
    {
        mutant::mutant_throw("Read/write error");
    }
    return i;
}

template <typename Out> Out &operator<<(Out &o, gpu_mesh const &data)
{
    try
    {
        o.writeDword(data.Version);

        o << data.base();

        o.writeDword(data.vertexFormat);
        o.writeDword(data.primitiveType);

        o.writeBool((data.skinInfo != 0));
        if (data.skinInfo)
        {
            o << *data.skinInfo;
        }
    }
    catch (mutant::EIoEof &)
    {
        mutant::mutant_throw("Unexpected end-of-file (file may be corrupted)");
    }
    catch (mutant::EIoError &)
    {
        mutant::mutant_throw("Read/write error");
    }
    return o;
}

} // namespace data
} // namespace mutalisk
