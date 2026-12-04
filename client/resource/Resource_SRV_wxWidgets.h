#pragma once
#include <wx/wx.h>
#include <fstream>

namespace Resource_SRV
{
    namespace wxWidgets {
        void wxButtonDeleter(wxButton* obj);
        void wxTextCtrlDeleter(wxTextCtrl* obj);

        /// <summary>
        /// wxWidgets 3.0.5 doesn't support `new wxLogStream(&logFile, wxConvUTF8)`
        /// These code should do same thing
        /// </summary>
        class wxLogStream_UTF8 : public wxLog {
        public:
            explicit wxLogStream_UTF8(std::ofstream* ostr) : m_ostr(ostr) {}
        protected:
            void DoLogText(const wxString& msg) override {
                if (m_ostr && m_ostr->is_open()) {
                    // Line must be a named variable, not `(msg + wxS('\n')).ToUTF8()` in one expression
                    // ToUTF8 may answer a buffer borrowed from the temporary wxString
                    // The temporary is destroyed at end of statement and DEBUG fill that memory with 0xDD
                    const wxString line = msg + wxS('\n');
                    const wxScopedCharBuffer utf8Buf = line.ToUTF8();
                    m_ostr->write(utf8Buf.data(), utf8Buf.length());
                    m_ostr->flush();
                }
            }
        private:
            std::ofstream* m_ostr;
        };
    }
}
