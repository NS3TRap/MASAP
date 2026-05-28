#pragma once

#include <vector>
#include <unordered_map>
#include <cmath>

#define GINI "Gini"
#define INFORMATION_GAIN "Entropy"
#define CHI_SQUARE "ChiSquare"

namespace masap::interfaces::mlmodel
{
	class ISplitCriterion
	{
	public:
		virtual ~ISplitCriterion() = default;

		// Existing API: calculate impurity/score from list of labels
		virtual double calc(const _STD vector<int>& labels) const = 0;

		// New API: calculate impurity/score from label counts and total size.
		// Default implementation reconstructs labels vector and calls `calc` for compatibility.
		virtual double calcFromCounts(const _STD unordered_map<int, int>& counts, size_t total) const;

		// Direction: return true if LOWER score is better (to be minimized).
		// Default: true (impurity measures like Gini/Entropy must be minimized).
		virtual bool lowerIsBetter() const;
	};

	class GiniImpurity : public ISplitCriterion
	{
	public:
		double calc(const _STD vector<int>& labels) const override;
		double calcFromCounts(const _STD unordered_map<int, int>& counts, size_t total) const override;
	};

	class Entropy : public ISplitCriterion
	{
	public:
		double calc(const _STD vector<int>& labels) const override;
		double calcFromCounts(const _STD unordered_map<int, int>& counts, size_t total) const override;
	};

	class ChiSquare : public ISplitCriterion
	{
		public:
		double calc(const _STD vector<int>& labels) const override;
		double calcFromCounts(const _STD unordered_map<int, int>& counts, size_t total) const override;

		// χ² should be maximized (bigger statistic -> stronger deviation)
		bool lowerIsBetter() const override;
	};
}