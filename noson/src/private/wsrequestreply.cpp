/*
 *      Copyright (C) 2026 Jean-Luc Barriere
 *
 *  This library is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU Lesser General Public License as published
 *  by the Free Software Foundation; either version 3, or (at your option)
 *  any later version.
 *
 *  This library is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 *  GNU Lesser General Public License for more details.
 *
 *  You should have received a copy of the GNU Lesser General Public License
 *  along with this library; see the file COPYING.  If not, write to
 *  the Free Software Foundation, 51 Franklin Street, Fifth Floor, Boston,
 *  MA 02110-1301 USA
 *  http://www.gnu.org/copyleft/gpl.html
 *
 */

#include "wsrequestreply.h"
#include "wsreplychunked.h"
#include "builtin.h"
#include "debug.h"

#include <algorithm>

using namespace NSROOT;

namespace
{
std::string encap_str(const std::string& str)
{
  std::string val;
  val.reserve(str.size() + sizeof(long));
  val.push_back('\"');
  for (auto& c : str)
  {
    if (c == '"')
      val.push_back('\\');
    val.push_back(c);
  }
  val.push_back('\"');
  return val;
}
}

WSRequestReply::WSRequestReply(WSRequestBroker& rb)
: m_broker(rb)
, m_stage(STAGE_HEADER)
, m_chunked(nullptr)
{
}

WSRequestReply::~WSRequestReply()
{
  if (m_chunked)
    delete m_chunked;
}

void WSRequestReply::SetHeader(WS_HEADER header, const std::string& str, bool encap /*= false*/)
{
  const char* key = ws_header_to_upperstr(header);
  if (str.empty())
  {
    m_headers.erase(key);
    return;
  }
  WSHeader& h = m_headers[key];
  h.SetName(ws_header_to_str(header));
  if (encap)
    h.SetValue(encap_str(str));
  else
    h.SetValue(str);
}

void WSRequestReply::SetHeader(WS_HEADER header, uint32_t num)
{
  BUILTIN_BUFFER str;
  uint32_to_string(num, &str);
  SetHeader(header, str.data);
}

void WSRequestReply::AddHeader(WS_HEADER header, const std::string& str, bool encap /*= false*/)
{
  const char* hs = ws_header_to_str(header);
  AddHeader(hs, str, encap);
}

void WSRequestReply::AddHeader(WS_HEADER header, uint32_t num)
{
  BUILTIN_BUFFER str;
  uint32_to_string(num, &str);
  AddHeader(header, str.data);
}

void WSRequestReply::AddHeader(const std::string& headerStr, const std::string& str, bool encap /*= false*/)
{
  if (str.empty() || headerStr.empty())
    return;
  std::string key(headerStr);
  std::transform(key.begin(), key.end(), key.begin(), ::toupper);
  WSHeader& h = m_headers[key];
  h.SetName(headerStr);
  if (encap)
    h.AddValue(encap_str(str));
  else
    h.AddValue(str);
}

bool WSRequestReply::ResetReply()
{
  if (m_stage != STAGE_HEADER)
  {
    DBG(DBG_ERROR, "%s: bad stage (%d)\n", __FUNCTION__, m_stage);
    return false;
  }
  m_headers.clear();
  return true;
}

bool WSRequestReply::CloseReply(WS_STATUS status)
{
  if (m_broker.GetRequestMethod() != WS_METHOD_Head &&
          status != WS_STATUS_204_No_Content &&
          status != WS_STATUS_304_Not_modified)
  {
    // persistent connection (keep-alive) requires that the body length be
    // explicitly specified
    SetHeader(WS_HEADER_Content_Length, "0");
  }
  return PostReply(status);
}

bool WSRequestReply::PostReply(WS_STATUS status)
{
  if (m_stage != STAGE_HEADER)
  {
    DBG(DBG_ERROR, "%s: bad stage (%d)\n", __FUNCTION__, m_stage);
    return false;
  }
  if (status == WS_STATUS_UNKNOWN)
  {
    DBG(DBG_ERROR, "%s: invalid status\n", __FUNCTION__);
    return false;
  }

  m_stage = STAGE_CLOSE;
  // setting the status will update the keep-alive state
  m_broker.SetStatus(status);

  // define the server header
  SetHeader(WS_HEADER_Server, SERVER_SOFTWARE);

  // do not change the connection header already configured for a specific
  // purpose (upgrade), otherwise, add the configuration based on the current
  // keep-alive status
  if (m_headers.find(ws_header_to_upperstr(WS_HEADER_Connection)) == m_headers.end())
  {
    // set the connection headers according to the status of keep-alive
    if (m_broker.IsKeepAlive())
    {
      SetHeader(WS_HEADER_Connection, ws_header_to_str(WS_HEADER_Keep_ALive));
      std::string tmp;
      tmp.reserve(15);
      unsigned tm = (((unsigned)m_broker.GetTimeout() >> 3) * 8389U) >> 20;
      BUILTIN_BUFFER buf;
      uint32_to_string(tm, &buf);
      tmp.append("timeout=").append(buf.data);
      SetHeader(WS_HEADER_Keep_ALive, tmp);
    }
    else
    {
      SetHeader(WS_HEADER_Connection, "close");
    }
  }

  std::string data;
  data.reserve(127);
  data.append(SERVER_PROTOCOL " ")
      .append(ws_status_to_numstr(status))
      .append(" ")
      .append(ws_status_to_msgstr(status))
      .append(WS_CRLF);

  if (!m_broker.ReplyData(data.c_str(), data.size()))
    return false;

  for (auto& e : m_headers)
  {
    for (auto it = e.second.cbegin(); it != e.second.cend(); ++it)
    {
      data.assign(e.second.Name()).append(": ").append(*it);
      data.append(WS_CRLF);
      if (!m_broker.ReplyData(data.c_str(), data.size()))
        return false;
    }
  }
  return m_broker.ReplyData(WS_CRLF, WS_CRLF_LEN);
}

bool WSRequestReply::PostInterim(WS_STATUS status)
{
  if (m_stage != STAGE_HEADER)
  {
    DBG(DBG_ERROR, "%s: bad stage (%d)\n", __FUNCTION__, m_stage);
    return false;
  }
  if (status == WS_STATUS_UNKNOWN)
  {
    DBG(DBG_ERROR, "%s: invalid status\n", __FUNCTION__);
    return false;
  }

  std::string data;
  data.reserve(127);
  data.append(SERVER_PROTOCOL " ")
      .append(ws_status_to_numstr(status))
      .append(" ")
      .append(ws_status_to_msgstr(status))
      .append(WS_CRLF);

  if (!m_broker.ReplyData(data.c_str(), data.size()))
    return false;

  for (auto& e : m_headers)
  {
    for (auto it = e.second.cbegin(); it != e.second.cend(); ++it)
    {
      data.assign(e.second.Name()).append(": ").append(*it);
      data.append(WS_CRLF);
      if (!m_broker.ReplyData(data.c_str(), data.size()))
        return false;
    }
  }

  // clear reply for reuse
  ResetReply();

  return m_broker.ReplyData(WS_CRLF, WS_CRLF_LEN);
}

bool WSRequestReply::BeginContent(WS_STATUS status, int chunkSize)
{
  AddHeader(WS_HEADER_Transfer_Encoding, "chunked");
  if (!PostReply(status))
    return false;
  m_chunked = new WSReplyChunked(m_broker, chunkSize);
  m_stage = STAGE_CONTENT;
  m_broker.SetStatus(status);
  return true;
}

bool WSRequestReply::WriteData(const char* data, int len)
{
  if (m_stage != STAGE_CONTENT)
  {
    DBG(DBG_ERROR, "%s: bad stage (%d)\n", __FUNCTION__, m_stage);
    return false;
  }
  if (m_chunked->Write(data, len) == len)
    return true;
  return false;
}

int WSRequestReply::WriteFileStream(FILE* file)
{
  if (m_stage != STAGE_CONTENT)
  {
    DBG(DBG_ERROR, "%s: bad stage (%d)\n", __FUNCTION__, m_stage);
    return (-1);
  }
  return m_chunked->WriteFileStream(file);
}

int WSRequestReply::WriteFileStream(FILE* file, unsigned maxlen)
{
  if (m_stage != STAGE_CONTENT)
  {
    DBG(DBG_ERROR, "%s: bad stage (%d)\n", __FUNCTION__, m_stage);
    return (-1);
  }
  return m_chunked->WriteFileStream(file, maxlen);
}

int WSRequestReply::WriteInputStream(InputStream& in)
{
  if (m_stage != STAGE_CONTENT)
  {
    DBG(DBG_ERROR, "%s: bad stage (%d)\n", __FUNCTION__, m_stage);
    return (-1);
  }
  return m_chunked->WriteInputStream(in);
}

bool WSRequestReply::WriteString(const char* str)
{
  if (m_stage != STAGE_CONTENT)
  {
    DBG(DBG_ERROR, "%s: bad stage (%d)\n", __FUNCTION__, m_stage);
    return false;
  }
  return m_chunked->Write(str, strlen(str));
}

bool WSRequestReply::CloseContent()
{
  if (m_stage == STAGE_CLOSE)
    return true;
  if (m_stage != STAGE_CONTENT)
    return false;
  m_stage = STAGE_CLOSE;
  if (!m_chunked->Flush())
    DBG(DBG_ERROR, "%s: chunk flush failed\n", __FUNCTION__);
  delete m_chunked;
  m_chunked = nullptr;
  return true;
}

WSRequestReply::STAGE WSRequestReply::Abort()
{
   STAGE s = m_stage;
   m_stage = STAGE_CLOSE;
   return s;
}

void WSRequestReply::ReturnStatus(WSRequestBroker& rb, WS_STATUS status)
{
  // build the status page
  std::string content;
  content.reserve(255);
  content.append("<!DOCTYPE html><html lang=\"en\"><head><title>");
  content.append(ws_status_to_numstr(status));
  content.append("</title></head><body><h1 style=\"text-align: center;\">");
  content.append(ws_status_to_numstr(status)).append(" ");
  content.append(ws_status_to_msgstr(status));
  content.append("</h1></body></html>");
  // make basic reply without encoding
  WSRequestReply rr(rb);
  rr.AddHeader(WS_HEADER_Content_Type, "text/html");
  rr.AddHeader(WS_HEADER_Content_Length, (uint32_t)content.size());
  if (rr.PostReply(status))
    rb.ReplyData(content.c_str(), content.size());
}
