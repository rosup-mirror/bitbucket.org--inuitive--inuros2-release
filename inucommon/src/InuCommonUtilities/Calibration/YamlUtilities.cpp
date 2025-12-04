#include "YamlUtilities.h"

#include <boost/filesystem.hpp>
#include <yaml-cpp/yaml.h>

using namespace InuCommon;
using namespace std;

template <typename MapMergePolicy, typename SeqMergePolicy>
class YamlNodeMerger : private MapMergePolicy, private SeqMergePolicy {
public:
    // Behavior method.
    void Merge(YAML::Node target, YAML::Node const& source) {

        switch (source.Type()) {
        case YAML::NodeType::Scalar:
            target = source.Scalar();
            break;
        case YAML::NodeType::Map:
            if (target.Type() == YAML::NodeType::Scalar)
            {
                target = YAML::Clone(source);
            }

            else
            {
                MapMergePolicy::Merge(target, source, *this);
            }
            break;
        case YAML::NodeType::Sequence:
            SeqMergePolicy::Merge(target, source, *this);
            break;
        case YAML::NodeType::Null:
            break;
        case YAML::NodeType::Undefined:
            break;
        }
    }
};

class MapMergePolicy {
protected:
    template <class YamlNodeMerger>
    void Merge(YAML::Node target, YAML::Node const& source, YamlNodeMerger& iNodeMerger) {
        for (auto const& j : source) {
            const auto& key = j.first.Scalar();
            if (target[key].IsDefined()) {
                iNodeMerger.Merge(target[key], j.second);
            }
            else {
                target[key] = YAML::Clone(j.second);  // Clone to preserve styling
            }
        }
    }
};


class SeqMergePolicy {
protected:
    template <class YamlNodeMerger>
    void Merge(YAML::Node target, YAML::Node const& source, YamlNodeMerger& merger) {
        for (std::size_t i = 0; i != source.size(); ++i) {
            target.push_back(YAML::Clone(source[i]));  // just add, allow duplicates ([1,2] + [2,3,4] = [1,2,3,4]
        }
    }
};

class SeqTakeSourcePolicy {
protected:
    template <class YamlNodeMerger>
    void Merge(YAML::Node target, YAML::Node const& source, YamlNodeMerger& merger) {
        // replace target with source
        target = YAML::Clone(source);
    }
};


using SimpleYamlMerger = YamlNodeMerger<MapMergePolicy, SeqMergePolicy>;
using YamlMergerTakeSourceSeq = YamlNodeMerger<MapMergePolicy, SeqTakeSourcePolicy>;


void InuCommon::CYamlUtilities::Merge(YAML::Node target, YAML::Node const& source)
{
    YamlMergerTakeSourceSeq merger;
    merger.Merge(target, source);
}
