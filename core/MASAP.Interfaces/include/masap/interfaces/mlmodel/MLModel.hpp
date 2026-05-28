#pragma once
#include <masap/interfaces/cstructure/CStructure.hpp>
#include <vector>
#include <random>

using namespace masap::interfaces::cstructure;

namespace masap::interfaces::mlmodel
{
	struct Sample
	{
		_STD vector<double> features; // Vector of signs
		int label;					  // Class label

		Sample(const _STD vector<double>& f, int l)
			: features(f), label(l) {
		}
		Sample() : label(0) {}
	};

	static void trainTestSplit(_STD vector<Sample> data,_STD vector<Sample>& train, _STD vector<Sample>& test, double trainRatio = 0.8, int seed = 50){
		_STD mt19937 rng(seed);
		_STD shuffle(data.begin(), data.end(), rng);

		size_t trainSize = static_cast<size_t>(data.size() * trainRatio);

		train.assign(data.begin(),data.begin() + trainSize);
		test.assign(data.begin() + trainSize,data.end());
	}

	template<typename _Ty>
	class MLModel
	{
	public:
		virtual ~MLModel() = default;
		virtual void fit(const _STD vector<Sample>& train, const _STD vector<Sample>& test) = 0;
		virtual _STD vector<int> predict(const _STD vector<Sample>& data) = 0;
		virtual const _Ty& getStructure() const = 0;
	};
}