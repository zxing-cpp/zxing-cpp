/*
* Copyright 2016 Nu-book Inc.
* Copyright 2016 ZXing authors
* Copyright 2020 Axel Waggershauser
*/
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include "ODRowReader.h"

namespace ZXing::OneD {

/**
* Decodes DataBar (formerly known as RSS) symbols, including truncated and stacked variants. See ISO/IEC 24724:2006.
*/
class DataBarReader : public RowReader
{
	bool stacked = true;

public:
	explicit DataBarReader(const ReaderOptions& opts)
		: RowReader(opts),
		  stacked(!_opts.hasFormat(BarcodeFormat::DataBarOmni) || _opts.hasFormat(BarcodeFormat::DataBar) || _opts.tryHarder())
	{}

	BarcodeData decodePattern(int rowNumber, PatternView& next, std::unique_ptr<DecodingState>& state) const override;
};

} // namespace ZXing::OneD
