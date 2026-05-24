#include <masap/decisiontree/ISplitCriterion.hpp>

namespace masap::interfaces::mlmodel {
	double ISplitCriterion::calcFromCounts(const _STD unordered_map<int, int>& counts, size_t total) const {
		_STD vector<int> labels;
		labels.reserve(total);
		for (const auto& p : counts) {
			for (int i = 0; i < p.second; ++i)
				labels.push_back(p.first);
		}
		return calc(labels);
	}

	bool ISplitCriterion::lowerIsBetter() const {
		return true;
	}

	double GiniImpurity::calc(const _STD vector<int>& labels) const {
		if (labels.empty())
			return 0.0;

		_STD unordered_map<int, int> counts;

		for (const int label : labels)
			++counts[label];

		const double total = static_cast<double>(labels.size());
		double gini = 1.0;

		for (const auto& entry : counts) {
			const double p = static_cast<double>(entry.second) / total;
			gini -= p * p;
		}

		return gini;
	}

	double GiniImpurity::calcFromCounts(const _STD unordered_map<int, int>& counts, size_t total) const {
		if (counts.empty() || total == 0) return 0.0;
		double gini = 1.0;
		const double t = static_cast<double>(total);
		for (const auto& entry : counts) {
			double pclass = static_cast<double>(entry.second) / t;
			gini -= pclass * pclass;
		}
		return gini;
	}

	double Entropy::calc(const _STD vector<int>& labels) const {
		if (labels.empty())
			return 0.0;

		_STD unordered_map<int, int> counts;

		for (const int label : labels)
			++counts[label];

		const double total = static_cast<double>(labels.size());
		double entropy = 0.0;

		for (const auto& entry : counts) {
			const double p = static_cast<double>(entry.second) / total;

			if (p > 0.0)
				entropy -= p * _STD log2(p);
		}

		return entropy;
	}

	double Entropy::calcFromCounts(const _STD unordered_map<int, int>& counts, size_t total) const {
		if (counts.empty() || total == 0) return 0.0;
		double entropy = 0.0;
		double t = static_cast<double>(total);
		for (const auto &entry : counts) {
			double prob = static_cast<double>(entry.second) / t;
			if (prob > 0.0) entropy -= prob * _STD log2(prob);
		}
		return entropy;
	}

	double ChiSquare::calc(const _STD vector<int>& labels) const {
		if (labels.empty())
			return 0.0;

		_STD unordered_map<int, int> counts;

		for (const int label : labels)
			++counts[label];

		const double total = static_cast<double>(labels.size());
		const double expected = total / static_cast<double>(counts.size());

		double chiSquare = 0.0;

		for (const auto& entry : counts) {
			const double observed = static_cast<double>(entry.second);
			const double diff = observed - expected;
			chiSquare += (diff * diff) / expected;
		}

		return chiSquare;
	}

	double ChiSquare::calcFromCounts(const _STD unordered_map<int, int>& counts, size_t total) const {
		if (counts.empty() || total == 0) return 0.0;
		double t = static_cast<double>(total);
		double expected = t / static_cast<double>(counts.size());
		double chiSquare = 0.0;
		for (const auto &entry : counts) {
			double diff = static_cast<double>(entry.second) - expected;
			chiSquare += (diff * diff) / expected;
		}
		return chiSquare;
	}

	// ChiSquare should be maximized, so indicate that
	bool ChiSquare::lowerIsBetter() const {
		return false;
	}

}