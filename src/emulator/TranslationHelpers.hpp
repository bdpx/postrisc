#pragma once

namespace postrisc {

/***************************************************************************
* exception helpers: code/data/backstore
***************************************************************************/
class InstructionHelper {
public:
    static Result invalid_address      () { return Result::instruction_invalid_address; }
    static Result unaligned_address    () { return Result::instruction_unaligned_address; }
    static Result page_not_present     () { return Result::instruction_page_not_present; }
    static Result access_right         () { return Result::instruction_access_right; }
    static Result debug                () { return Result::instruction_debug; }
};

class DataHelper {
public:
    static Result invalid_address      () { return Result::data_invalid_address; }
    static Result unaligned_address    () { return Result::data_unaligned_address; }
    static Result page_not_present     () { return Result::data_page_not_present; }
    static Result access_right         () { return Result::data_access_right; }
    static Result debug                () { return Result::data_debug; }
};

class BackstoreHelper {
public:
    static Result invalid_address      () { return Result::backstore_invalid_address; }
    static Result unaligned_address    () { return Result::backstore_unaligned_address; }
    static Result page_not_present     () { return Result::backstore_page_not_present; }
    static Result access_right         () { return Result::backstore_access_right; }
    static Result debug                () { return Result::backstore_debug; }
};

} // namespace postrisc
