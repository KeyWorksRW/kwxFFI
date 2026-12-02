#include "kwx_wrapper.h"

#include <limits>

// wxWidgets exposes numeric validation only through the wxIntegerValidator<>
// and wxFloatingPointValidator<> class templates (wx/valnum.h), so a concrete
// class is required for a stable C ABI type. It forwards validation and data
// transfer to the appropriate template and stores the value that template
// points at, mirroring the wxRuby3 IntegerValidator and FloatValidator classes.
class wxNumValidator : public wxValidator
{
public:
    wxNumValidator(bool use_double, int style) :
        m_use_double(use_double), m_style(style), m_min_long(std::numeric_limits<long>::min()),
        m_max_long(std::numeric_limits<long>::max()),
        m_min_double(-std::numeric_limits<double>::max()),
        m_max_double(std::numeric_limits<double>::max()), m_value_long(0), m_value_double(0.0),
        m_integer_validator(nullptr), m_float_validator(nullptr)
    {
        CreateDelegate();
    }

    wxNumValidator(const wxNumValidator& other) :
        wxValidator(other), m_use_double(other.m_use_double), m_style(other.m_style),
        m_min_long(other.m_min_long), m_max_long(other.m_max_long),
        m_min_double(other.m_min_double), m_max_double(other.m_max_double),
        m_value_long(other.m_value_long), m_value_double(other.m_value_double),
        m_integer_validator(nullptr), m_float_validator(nullptr)
    {
        CreateDelegate();
    }

    ~wxNumValidator() override
    {
        delete m_integer_validator;
        delete m_float_validator;
    }

    wxObject* Clone() const override { return new wxNumValidator(*this); }

    bool Validate(wxWindow* parent) override
    {
        if (m_integer_validator)
        {
            return m_integer_validator->Validate(parent);
        }
        return m_float_validator->Validate(parent);
    }

    bool TransferToWindow() override
    {
        if (m_integer_validator)
        {
            return m_integer_validator->TransferToWindow();
        }
        return m_float_validator->TransferToWindow();
    }

    bool TransferFromWindow() override
    {
        if (m_integer_validator)
        {
            return m_integer_validator->TransferFromWindow();
        }
        return m_float_validator->TransferFromWindow();
    }

    void SetWindow(wxWindow* window) override
    {
        wxValidator::SetWindow(window);
        if (m_integer_validator)
        {
            m_integer_validator->SetWindow(window);
        }
        else
        {
            m_float_validator->SetWindow(window);
        }
    }

    void SetStyle(int style)
    {
        m_style = style;
        if (m_integer_validator)
        {
            m_integer_validator->SetStyle(style);
        }
        else
        {
            m_float_validator->SetStyle(style);
        }
    }

    // Only the floating-point delegate has a notion of fractional digits; the integer
    // validator ignores this setting.
    void SetPrecision(int precision)
    {
        if (m_float_validator)
        {
            m_float_validator->SetPrecision(static_cast<unsigned>(precision));
        }
    }
    int GetStyle() const { return m_style; }

    void SetMinLong(long min_value)
    {
        m_min_long = min_value;
        if (m_integer_validator)
        {
            m_integer_validator->SetMin(min_value);
        }
    }

    long GetMinLong() const { return m_min_long; }

    void SetMaxLong(long max_value)
    {
        m_max_long = max_value;
        if (m_integer_validator)
        {
            m_integer_validator->SetMax(max_value);
        }
    }

    long GetMaxLong() const { return m_max_long; }

    void SetMinDouble(double min_value)
    {
        m_min_double = min_value;
        if (m_float_validator)
        {
            m_float_validator->SetMin(min_value);
        }
    }

    double GetMinDouble() const { return m_min_double; }

    void SetMaxDouble(double max_value)
    {
        m_max_double = max_value;
        if (m_float_validator)
        {
            m_float_validator->SetMax(max_value);
        }
    }

    double GetMaxDouble() const { return m_max_double; }

    void SetValueLong(long value) { m_value_long = value; }

    long GetValueLong() const { return m_value_long; }

    void SetValueDouble(double value) { m_value_double = value; }

    double GetValueDouble() const { return m_value_double; }

    bool IsInRangeLong(long value) const { return value >= m_min_long && value <= m_max_long; }

    bool IsInRangeDouble(double value) const
    {
        return value >= m_min_double && value <= m_max_double;
    }

private:
    void CreateDelegate()
    {
        if (m_use_double)
        {
            m_float_validator = new wxFloatingPointValidator<double>(&m_value_double, m_style);
            m_float_validator->SetRange(m_min_double, m_max_double);
        }
        else
        {
            m_integer_validator =
                new wxIntegerValidator<long>(&m_value_long, m_min_long, m_max_long, m_style);
        }
    }

    bool m_use_double;
    int m_style;
    long m_min_long;
    long m_max_long;
    double m_min_double;
    double m_max_double;
    long m_value_long;
    double m_value_double;
    wxIntegerValidator<long>* m_integer_validator;
    wxFloatingPointValidator<double>* m_float_validator;
};

// wxIntegerValidator<T> — the concrete integer validator instantiations the C surface
// exposes: <unsigned> (the TUInt family), <int> (signed 32-bit) and <unsigned short>
// (16-bit).  wx/valnum.h declares the template, so each C factory names the pointer it
// retains, and every handle uses the same accessors: this non-template interface reaches
// the per-type implementation virtually, so a handle must never be reinterpreted as one
// particular specialization.
//
// The value-less constructor keeps the original contract: the wrapper owns the value the
// template points at, so TransferToWindow()/TransferFromWindow() work without a caller-owned
// variable.  The value-taking constructors bind the template to the CALLER's storage
// instead, so a port can keep its own variable in sync with the dialog exactly as
// wxIntegerValidator<T>(T* value, ...) does (wx/valnum.h:384).
class kwxIntegerValidatorBase : public wxValidator
{
public:
    // Values and ranges cross the C surface as TUInt (uint32_t) for every instantiation;
    // each typed subclass narrows them to its own T.
    virtual void SetRange(uint32_t min_value, uint32_t max_value) = 0;
    virtual uint32_t GetMin() const = 0;
    virtual uint32_t GetMax() const = 0;
    virtual void SetStyle(int style) = 0;
    virtual int GetStyle() const = 0;
    virtual void SetValue(uint32_t value) = 0;
    virtual uint32_t GetValue() const = 0;

protected:
    kwxIntegerValidatorBase() = default;
    kwxIntegerValidatorBase(const kwxIntegerValidatorBase&) = default;
};

template <typename ValueType>
class kwxIntegerValidatorOf final : public kwxIntegerValidatorBase
{
public:
    // The parameter order mirrors wxIntegerValidator<T>(T*, T, T, int) (wx/valnum.h:384).
    // NOLINTNEXTLINE(bugprone-identical-type-multi-param)
    kwxIntegerValidatorOf(ValueType* value, ValueType min_value, ValueType max_value, int style) :
        m_owned_value(0), m_value(value != nullptr ? value : &m_owned_value), m_style(style),
        m_delegate(m_value, min_value, max_value, style)
    {
    }

    kwxIntegerValidatorOf(const kwxIntegerValidatorOf& other) :
        kwxIntegerValidatorBase(other), m_owned_value(other.m_owned_value),
        // wx clones a validator when it is attached to a window, so the clone must keep
        // pointing at the caller's storage; only the owned member moves to the new object.
        m_value(other.m_value == &other.m_owned_value ? &m_owned_value : other.m_value),
        m_style(other.m_style),
        m_delegate(m_value, other.m_delegate.GetMin(), other.m_delegate.GetMax(), other.m_style)
    {
    }

    wxObject* Clone() const override { return new kwxIntegerValidatorOf(*this); }

    bool Validate(wxWindow* parent) override { return m_delegate.Validate(parent); }
    bool TransferToWindow() override { return m_delegate.TransferToWindow(); }
    bool TransferFromWindow() override { return m_delegate.TransferFromWindow(); }

    void SetWindow(wxWindow* window) override
    {
        wxValidator::SetWindow(window);
        m_delegate.SetWindow(window);
    }

    void SetRange(uint32_t min_value, uint32_t max_value) override
    {
        m_delegate.SetRange(static_cast<ValueType>(min_value), static_cast<ValueType>(max_value));
    }

    uint32_t GetMin() const override { return static_cast<uint32_t>(m_delegate.GetMin()); }
    uint32_t GetMax() const override { return static_cast<uint32_t>(m_delegate.GetMax()); }

    void SetStyle(int style) override
    {
        m_style = style;
        m_delegate.SetStyle(style);
    }
    int GetStyle() const override { return m_style; }

    void SetValue(uint32_t value) override { *m_value = static_cast<ValueType>(value); }
    uint32_t GetValue() const override { return static_cast<uint32_t>(*m_value); }

private:
    ValueType m_owned_value;
    ValueType* m_value;
    int m_style;
    wxIntegerValidator<ValueType> m_delegate;
};

// The unsigned (32-bit) instantiation keeps the original handle type name.
using kwxIntegerValidator = kwxIntegerValidatorOf<unsigned>;

extern "C"
{
    EXPORT void* wxNumValidator_Create(bool use_double, int style)
    {
        return static_cast<void*>(new wxNumValidator(use_double, style));
    }

    EXPORT void wxNumValidator_Delete(wxNumValidator* self)
    {
        delete self;
    }

    EXPORT void wxNumValidator_SetStyle(wxNumValidator* self, int style)
    {
        self->SetStyle(style);
    }

    EXPORT void wxNumValidator_SetPrecision(wxNumValidator* self, int precision)
    {
        self->SetPrecision(precision);
    }

    EXPORT int wxNumValidator_GetStyle(wxNumValidator* self)
    {
        return self->GetStyle();
    }

    EXPORT void wxNumValidator_SetMin(wxNumValidator* self, long min_value)
    {
        self->SetMinLong(min_value);
    }

    EXPORT long wxNumValidator_GetMin(wxNumValidator* self)
    {
        return self->GetMinLong();
    }

    EXPORT void wxNumValidator_SetMax(wxNumValidator* self, long max_value)
    {
        self->SetMaxLong(max_value);
    }

    EXPORT long wxNumValidator_GetMax(wxNumValidator* self)
    {
        return self->GetMaxLong();
    }

    EXPORT void wxNumValidator_SetRange(wxNumValidator* self, long min_value, long max_value)
    {
        self->SetMinLong(min_value);
        self->SetMaxLong(max_value);
    }

    EXPORT void wxNumValidator_SetMinDouble(wxNumValidator* self, double min_value)
    {
        self->SetMinDouble(min_value);
    }

    EXPORT double wxNumValidator_GetMinDouble(wxNumValidator* self)
    {
        return self->GetMinDouble();
    }

    EXPORT void wxNumValidator_SetMaxDouble(wxNumValidator* self, double max_value)
    {
        self->SetMaxDouble(max_value);
    }

    EXPORT double wxNumValidator_GetMaxDouble(wxNumValidator* self)
    {
        return self->GetMaxDouble();
    }

    EXPORT void wxNumValidator_SetRangeDouble(wxNumValidator* self, double min_value,
                                              double max_value)
    {
        self->SetMinDouble(min_value);
        self->SetMaxDouble(max_value);
    }

    EXPORT void wxNumValidator_SetValue(wxNumValidator* self, long value)
    {
        self->SetValueLong(value);
    }

    EXPORT long wxNumValidator_GetValue(wxNumValidator* self)
    {
        return self->GetValueLong();
    }

    EXPORT void wxNumValidator_SetValueDouble(wxNumValidator* self, double value)
    {
        self->SetValueDouble(value);
    }

    EXPORT double wxNumValidator_GetValueDouble(wxNumValidator* self)
    {
        return self->GetValueDouble();
    }

    EXPORT int wxNumValidator_IsInRange(wxNumValidator* self, long value)
    {
        return self->IsInRangeLong(value);
    }

    EXPORT int wxNumValidator_IsInRangeDouble(wxNumValidator* self, double value)
    {
        return self->IsInRangeDouble(value);
    }

    // wxIntegerValidator<T>.  The receivers and constructor results are void* because the
    // declared class name (wxIntegerValidator) is a C++ template in wx/valnum.h and cannot
    // be named as a type here.  The handles are interchangeable with the accessors below.
    EXPORT void* wxIntegerValidator_Create(uint32_t min_value, uint32_t max_value, int style)
    {
        return static_cast<void*>(new kwxIntegerValidator(nullptr, static_cast<unsigned>(min_value),
                                                          static_cast<unsigned>(max_value), style));
    }

    // Binds the validator to the caller's storage (see the declaration in
    // kwx_dialogs_extra.h): TransferFromWindow() writes *value.  wxIntegerValidator_Create
    // keeps the owned-value contract for ABI compatibility.
    EXPORT void* wxIntegerValidator_CreateWithValue(unsigned* value, uint32_t min_value,
                                                    uint32_t max_value, int style)
    {
        return static_cast<void*>(new kwxIntegerValidator(value, static_cast<unsigned>(min_value),
                                                          static_cast<unsigned>(max_value), style));
    }

    // wxIntegerValidator<int> and wxIntegerValidator<unsigned short> differ only in the storage
    // the template points at; the accessors above dispatch through kwxIntegerValidatorBase.
    // NOLINTNEXTLINE(bugprone-identical-type-multi-param)
    EXPORT void* wxIntegerValidator_CreateWithInt(int* value, int min_value, int max_value,
                                                  int style)
    {
        return static_cast<void*>(
            new kwxIntegerValidatorOf<int>(value, min_value, max_value, style));
    }

    EXPORT void* wxIntegerValidator_CreateWithUShort(unsigned short* value,
                                                     unsigned short min_value,
                                                     unsigned short max_value, int style)
    {
        return static_cast<void*>(
            new kwxIntegerValidatorOf<unsigned short>(value, min_value, max_value, style));
    }

    EXPORT void wxIntegerValidator_Delete(void* self)
    {
        delete static_cast<kwxIntegerValidatorBase*>(self);
    }

    EXPORT void wxIntegerValidator_SetRange(void* self, uint32_t min_value, uint32_t max_value)
    {
        static_cast<kwxIntegerValidatorBase*>(self)->SetRange(min_value, max_value);
    }

    EXPORT void wxIntegerValidator_SetStyle(void* self, int style)
    {
        static_cast<kwxIntegerValidatorBase*>(self)->SetStyle(style);
    }

    EXPORT int wxIntegerValidator_GetStyle(void* self)
    {
        return static_cast<kwxIntegerValidatorBase*>(self)->GetStyle();
    }

    EXPORT void wxIntegerValidator_SetValue(void* self, uint32_t value)
    {
        static_cast<kwxIntegerValidatorBase*>(self)->SetValue(value);
    }

    EXPORT uint32_t wxIntegerValidator_GetValue(void* self)
    {
        return static_cast<kwxIntegerValidatorBase*>(self)->GetValue();
    }
}
